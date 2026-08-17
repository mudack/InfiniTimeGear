#pragma once

#include <array>
#include <cstdint>

namespace Pinetime {
  namespace Controllers {
    class FS;

    struct WorkDayEntry {
      uint32_t date = 0;
      uint16_t startMinutes = 0;
      uint16_t finishMinutes = 0;
      uint16_t breakMinutes = 0;
      bool hasWork = false;
    };

    struct WorkWeekEntry {
      uint16_t isoYear = 0;
      uint8_t isoWeek = 0;
      std::array<WorkDayEntry, 7> days {};
    };

    class WorklogController {
    public:
      enum class CommitResult : uint8_t { Ok, NoUpload, Incomplete, TooOld, StorageError };

      explicit WorklogController(FS& filesystem);

      void Load();
      bool GetWeek(uint8_t index, WorkWeekEntry& week) const;

      bool BeginWeek(uint16_t isoYear, uint8_t isoWeek);
      bool SetDay(uint8_t dayIndex, const WorkDayEntry& day);
      CommitResult CommitWeek();
      void AbortWeek();

      static uint16_t TotalMinutes(const WorkDayEntry& day);

    private:
      static constexpr uint32_t fileMagic = 0x574C4F47; // "WLOG"
      static constexpr uint8_t fileVersion = 1;
      static constexpr const char* fileName = "/worklog.bin";
      static constexpr const char* temporaryFileName = "/worklog.tmp";

      struct __attribute__((packed)) StoredWorkDay {
        uint32_t date;
        uint16_t startMinutes;
        uint16_t finishMinutes;
        uint16_t breakMinutes;
        uint8_t hasWork;
      };

      struct __attribute__((packed)) StoredWorkWeek {
        uint16_t isoYear;
        uint8_t isoWeek;
        StoredWorkDay days[7];
      };

      struct __attribute__((packed)) StoredData {
        uint32_t magic;
        uint8_t version;
        uint8_t weekCount;
        StoredWorkWeek weeks[2];
        uint32_t checksum;
      };

      FS& filesystem;
      std::array<WorkWeekEntry, 2> weeks {};
      uint8_t weekCount = 0;
      WorkWeekEntry stagingWeek {};
      bool uploadInProgress = false;

      bool Save(const std::array<WorkWeekEntry, 2>& data, uint8_t count);
      bool IsValidWeek(uint16_t isoYear, uint8_t isoWeek) const;
      bool IsValidDay(const WorkDayEntry& day) const;
      static bool IsNewer(const WorkWeekEntry& lhs, const WorkWeekEntry& rhs);
      static bool IsSameWeek(const WorkWeekEntry& lhs, const WorkWeekEntry& rhs);
      static uint32_t ComputeChecksum(const uint8_t* data, uint32_t size);
      static StoredWorkWeek ToStored(const WorkWeekEntry& week);
      static WorkWeekEntry FromStored(const StoredWorkWeek& week);
      void LoadDemoData();
    };
  }
}
