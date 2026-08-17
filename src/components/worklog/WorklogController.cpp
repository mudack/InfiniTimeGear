#include "components/worklog/WorklogController.h"

#include <cstring>

#include <FreeRTOS.h>
#include <task.h>
#include <littlefs/lfs.h>

#include "components/fs/FS.h"

using namespace Pinetime::Controllers;

WorklogController::WorklogController(FS& filesystem) : filesystem {filesystem} {
}

void WorklogController::Load() {
  StoredData stored {};
  lfs_file_t file;

  if (filesystem.FileOpen(&file, fileName, LFS_O_RDONLY) == LFS_ERR_OK) {
    const auto bytesRead = filesystem.FileRead(&file, reinterpret_cast<uint8_t*>(&stored), sizeof(stored));
    filesystem.FileClose(&file);

    const auto expectedChecksum = ComputeChecksum(reinterpret_cast<const uint8_t*>(&stored), sizeof(stored) - sizeof(stored.checksum));
    if (bytesRead == sizeof(stored) && stored.magic == fileMagic && stored.version == fileVersion && stored.weekCount <= weeks.size() &&
        stored.checksum == expectedChecksum) {
      bool valid = true;
      for (uint8_t index = 0; index < stored.weekCount; index++) {
        weeks[index] = FromStored(stored.weeks[index]);
        valid = valid && IsValidWeek(weeks[index].isoYear, weeks[index].isoWeek);
        for (const auto& day : weeks[index].days) {
          valid = valid && IsValidDay(day);
        }
      }
      if (valid) {
        weekCount = stored.weekCount;
        return;
      }
    }
  }

  LoadDemoData();
}

bool WorklogController::GetWeek(uint8_t index, WorkWeekEntry& week) const {
  taskENTER_CRITICAL();
  if (index >= weekCount) {
    taskEXIT_CRITICAL();
    return false;
  }
  week = weeks[index];
  taskEXIT_CRITICAL();
  return true;
}

bool WorklogController::BeginWeek(uint16_t isoYear, uint8_t isoWeek) {
  if (!IsValidWeek(isoYear, isoWeek)) {
    return false;
  }

  stagingWeek = {};
  stagingWeek.isoYear = isoYear;
  stagingWeek.isoWeek = isoWeek;
  uploadInProgress = true;
  return true;
}

bool WorklogController::SetDay(uint8_t dayIndex, const WorkDayEntry& day) {
  if (!uploadInProgress || dayIndex >= stagingWeek.days.size() || !IsValidDay(day)) {
    return false;
  }

  stagingWeek.days[dayIndex] = day;
  return true;
}

WorklogController::CommitResult WorklogController::CommitWeek() {
  if (!uploadInProgress) {
    return CommitResult::NoUpload;
  }

  for (const auto& day : stagingWeek.days) {
    if (!IsValidDay(day) || day.date == 0) {
      return CommitResult::Incomplete;
    }
  }

  std::array<WorkWeekEntry, 2> updatedWeeks {};
  uint8_t updatedCount;
  taskENTER_CRITICAL();
  updatedWeeks = weeks;
  updatedCount = weekCount;
  taskEXIT_CRITICAL();

  uint8_t matchingWeek = updatedCount;
  for (uint8_t index = 0; index < updatedCount; index++) {
    if (IsSameWeek(updatedWeeks[index], stagingWeek)) {
      matchingWeek = index;
      break;
    }
  }

  if (matchingWeek < updatedCount) {
    updatedWeeks[matchingWeek] = stagingWeek;
  } else if (updatedCount == 0 || IsNewer(stagingWeek, updatedWeeks[0])) {
    if (updatedCount == 0) {
      updatedCount = 1;
    } else if (updatedCount == updatedWeeks.size()) {
      updatedWeeks[1] = updatedWeeks[0];
    } else if (updatedCount == 1) {
      updatedWeeks[1] = updatedWeeks[0];
      updatedCount++;
    }
    updatedWeeks[0] = stagingWeek;
  } else if (updatedCount == 1 || IsNewer(stagingWeek, updatedWeeks[1])) {
    if (updatedCount == 1) {
      updatedCount++;
    }
    updatedWeeks[1] = stagingWeek;
  } else {
    AbortWeek();
    return CommitResult::TooOld;
  }

  if (!Save(updatedWeeks, updatedCount)) {
    return CommitResult::StorageError;
  }

  taskENTER_CRITICAL();
  weeks = updatedWeeks;
  weekCount = updatedCount;
  taskEXIT_CRITICAL();
  AbortWeek();
  return CommitResult::Ok;
}

void WorklogController::AbortWeek() {
  stagingWeek = {};
  uploadInProgress = false;
}

uint16_t WorklogController::TotalMinutes(const WorkDayEntry& day) {
  if (!day.hasWork || day.finishMinutes <= day.startMinutes || day.breakMinutes > day.finishMinutes - day.startMinutes) {
    return 0;
  }
  return day.finishMinutes - day.startMinutes - day.breakMinutes;
}

bool WorklogController::Save(const std::array<WorkWeekEntry, 2>& data, uint8_t count) {
  StoredData stored {};
  stored.magic = fileMagic;
  stored.version = fileVersion;
  stored.weekCount = count;
  for (uint8_t index = 0; index < count; index++) {
    stored.weeks[index] = ToStored(data[index]);
  }
  stored.checksum = ComputeChecksum(reinterpret_cast<const uint8_t*>(&stored), sizeof(stored) - sizeof(stored.checksum));

  lfs_file_t file;
  if (filesystem.FileOpen(&file, temporaryFileName, LFS_O_WRONLY | LFS_O_CREAT | LFS_O_TRUNC) != LFS_ERR_OK) {
    return false;
  }

  const auto bytesWritten = filesystem.FileWrite(&file, reinterpret_cast<const uint8_t*>(&stored), sizeof(stored));
  const auto closeResult = filesystem.FileClose(&file);
  if (bytesWritten != sizeof(stored) || closeResult != LFS_ERR_OK) {
    filesystem.FileDelete(temporaryFileName);
    return false;
  }

  if (filesystem.Rename(temporaryFileName, fileName) != LFS_ERR_OK) {
    filesystem.FileDelete(temporaryFileName);
    return false;
  }
  return true;
}

bool WorklogController::IsValidWeek(uint16_t isoYear, uint8_t isoWeek) const {
  return isoYear >= 2020 && isoYear <= 9999 && isoWeek >= 1 && isoWeek <= 53;
}

bool WorklogController::IsValidDay(const WorkDayEntry& day) const {
  if (day.date == 0) {
    return false;
  }

  const auto year = static_cast<uint16_t>(day.date / 10000);
  const auto month = static_cast<uint8_t>((day.date / 100) % 100);
  const auto dayOfMonth = static_cast<uint8_t>(day.date % 100);
  constexpr uint8_t daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (year < 2020 || month == 0 || month > 12 || dayOfMonth == 0) {
    return false;
  }
  uint8_t maximumDay = daysInMonth[month - 1];
  if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0)) {
    maximumDay = 29;
  }
  if (dayOfMonth > maximumDay) {
    return false;
  }

  if (!day.hasWork) {
    return true;
  }
  return day.startMinutes < 24 * 60 && day.finishMinutes < 24 * 60 && day.startMinutes < day.finishMinutes &&
         day.breakMinutes <= day.finishMinutes - day.startMinutes;
}

bool WorklogController::IsNewer(const WorkWeekEntry& lhs, const WorkWeekEntry& rhs) {
  return lhs.isoYear > rhs.isoYear || (lhs.isoYear == rhs.isoYear && lhs.isoWeek > rhs.isoWeek);
}

bool WorklogController::IsSameWeek(const WorkWeekEntry& lhs, const WorkWeekEntry& rhs) {
  return lhs.isoYear == rhs.isoYear && lhs.isoWeek == rhs.isoWeek;
}

uint32_t WorklogController::ComputeChecksum(const uint8_t* data, uint32_t size) {
  uint32_t checksum = 0xFFFFFFFF;
  for (uint32_t index = 0; index < size; index++) {
    checksum ^= data[index];
    for (uint8_t bit = 0; bit < 8; bit++) {
      checksum = (checksum >> 1) ^ (0xEDB88320 & -(checksum & 1));
    }
  }
  return ~checksum;
}

WorklogController::StoredWorkWeek WorklogController::ToStored(const WorkWeekEntry& week) {
  StoredWorkWeek stored {};
  stored.isoYear = week.isoYear;
  stored.isoWeek = week.isoWeek;
  for (uint8_t index = 0; index < week.days.size(); index++) {
    stored.days[index] = {week.days[index].date,
                          week.days[index].startMinutes,
                          week.days[index].finishMinutes,
                          week.days[index].breakMinutes,
                          static_cast<uint8_t>(week.days[index].hasWork)};
  }
  return stored;
}

WorkWeekEntry WorklogController::FromStored(const StoredWorkWeek& stored) {
  WorkWeekEntry week {};
  week.isoYear = stored.isoYear;
  week.isoWeek = stored.isoWeek;
  for (uint8_t index = 0; index < week.days.size(); index++) {
    week.days[index] = {stored.days[index].date,
                        stored.days[index].startMinutes,
                        stored.days[index].finishMinutes,
                        stored.days[index].breakMinutes,
                        stored.days[index].hasWork != 0};
  }
  return week;
}

void WorklogController::LoadDemoData() {
  weeks = {};
  weekCount = 2;

  weeks[0].isoYear = 2026;
  weeks[0].isoWeek = 32;
  weeks[0].days = {{{20260803, 600, 1090, 45, true},
                    {20260804, 480, 1100, 60, true},
                    {20260805, 480, 1098, 60, true},
                    {20260806, 485, 1040, 60, true},
                    {20260807, 480, 960, 30, true},
                    {20260808, 0, 0, 0, false},
                    {20260809, 0, 0, 0, false}}};

  weeks[1].isoYear = 2026;
  weeks[1].isoWeek = 31;
  weeks[1].days = {{{20260727, 480, 1020, 60, true},
                    {20260728, 495, 1050, 45, true},
                    {20260729, 480, 1080, 60, true},
                    {20260730, 480, 1020, 30, true},
                    {20260731, 480, 900, 30, true},
                    {20260801, 0, 0, 0, false},
                    {20260802, 0, 0, 0, false}}};
}
