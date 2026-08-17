#include "components/ble/WorklogService.h"

#include <array>

#include <FreeRTOS.h>
#include <task.h>
#include <host/ble_hs.h>
#include <nrf_log.h>

#include "systemtask/SystemTask.h"

using namespace Pinetime::Controllers;

constexpr ble_uuid128_t WorklogService::serviceUuid;
constexpr ble_uuid128_t WorklogService::controlPointUuid;
constexpr ble_uuid128_t WorklogService::responseUuid;
constexpr ble_uuid128_t WorklogService::infoUuid;

namespace {
  int WorklogServiceCallback(uint16_t connectionHandle, uint16_t attributeHandle, ble_gatt_access_ctxt* context, void* argument) {
    auto* service = static_cast<WorklogService*>(argument);
    return service->OnAccess(connectionHandle, attributeHandle, context);
  }
}

WorklogService::WorklogService(Pinetime::System::SystemTask& systemTask, WorklogController& worklogController)
  : systemTask {systemTask},
    worklogController {worklogController},
    characteristicDefinition {
      {.uuid = &controlPointUuid.u,
       .access_cb = WorklogServiceCallback,
       .arg = this,
       .flags = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_ENC,
       .val_handle = &controlPointHandle},
      {.uuid = &responseUuid.u,
       .access_cb = WorklogServiceCallback,
       .arg = this,
       .flags = BLE_GATT_CHR_F_NOTIFY,
       .val_handle = &responseHandle},
      {.uuid = &infoUuid.u, .access_cb = WorklogServiceCallback, .arg = this, .flags = BLE_GATT_CHR_F_READ, .val_handle = &infoHandle},
      {0}},
    serviceDefinition {{.type = BLE_GATT_SVC_TYPE_PRIMARY, .uuid = &serviceUuid.u, .characteristics = characteristicDefinition}, {0}} {
}

void WorklogService::Init() {
  int result = ble_gatts_count_cfg(serviceDefinition);
  ASSERT(result == 0);
  result = ble_gatts_add_svcs(serviceDefinition);
  ASSERT(result == 0);
}

int WorklogService::OnAccess(uint16_t connectionHandle, uint16_t attributeHandle, ble_gatt_access_ctxt* context) {
  if (attributeHandle == infoHandle && context->op == BLE_GATT_ACCESS_OP_READ_CHR) {
    constexpr std::array<uint8_t, 3> info = {protocolVersion, 2, 7};
    return os_mbuf_append(context->om, info.data(), info.size()) == 0 ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
  }

  if (attributeHandle == controlPointHandle && context->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
    if (!IsAuthorized(connectionHandle)) {
      return BLE_ATT_ERR_INSUFFICIENT_AUTHOR;
    }
    return HandleControlPoint(connectionHandle, context->om);
  }

  return BLE_ATT_ERR_UNLIKELY;
}

bool WorklogService::IsAuthorized(uint16_t connectionHandle) const {
  ble_gap_conn_desc description;
  if (ble_gap_conn_find(connectionHandle, &description) != 0) {
    return false;
  }
  return description.sec_state.encrypted && description.sec_state.bonded;
}

int WorklogService::HandleControlPoint(uint16_t connectionHandle, os_mbuf* buffer) {
  const auto packetLength = OS_MBUF_PKTLEN(buffer);
  if (packetLength < 1) {
    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
  }

  uint8_t opcodeValue;
  if (os_mbuf_copydata(buffer, 0, sizeof(opcodeValue), &opcodeValue) != 0) {
    return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
  }
  const auto opcode = static_cast<Opcode>(opcodeValue);

  if (opcode == Opcode::BeginWeek) {
    std::array<uint8_t, 4> packet;
    if (packetLength != packet.size() || os_mbuf_copydata(buffer, 0, packet.size(), packet.data()) != 0) {
      SendResponse(connectionHandle, opcode, Status::MalformedPacket);
      return 0;
    }
    const auto success = worklogController.BeginWeek(ReadUint16(packet.data() + 1), packet[3]);
    SendResponse(connectionHandle, opcode, success ? Status::Ok : Status::InvalidWeekOrDate);
    return 0;
  }

  if (opcode == Opcode::SetDay) {
    std::array<uint8_t, 13> packet;
    if (packetLength != packet.size() || os_mbuf_copydata(buffer, 0, packet.size(), packet.data()) != 0) {
      SendResponse(connectionHandle, opcode, Status::MalformedPacket);
      return 0;
    }

    if (packet[2] > 1) {
      SendResponse(connectionHandle, opcode, Status::InvalidTimeRange);
      return 0;
    }

    const WorkDayEntry day {ReadUint32(packet.data() + 3),
                            ReadUint16(packet.data() + 7),
                            ReadUint16(packet.data() + 9),
                            ReadUint16(packet.data() + 11),
                            packet[2] != 0};
    const auto success = worklogController.SetDay(packet[1], day);
    SendResponse(connectionHandle, opcode, success ? Status::Ok : Status::InvalidTimeRange);
    return 0;
  }

  if (opcode == Opcode::CommitWeek) {
    if (packetLength != 1) {
      SendResponse(connectionHandle, opcode, Status::MalformedPacket);
      return 0;
    }

    systemTask.PushMessage(Pinetime::System::Messages::DisableSleeping);
    while (!systemTask.IsSleepDisabled()) {
      vTaskDelay(pdMS_TO_TICKS(5));
    }
    const auto result = worklogController.CommitWeek();
    systemTask.PushMessage(Pinetime::System::Messages::EnableSleeping);

    Status status = Status::StorageError;
    switch (result) {
      case WorklogController::CommitResult::Ok:
        status = Status::Ok;
        break;
      case WorklogController::CommitResult::NoUpload:
        status = Status::NoUploadInProgress;
        break;
      case WorklogController::CommitResult::Incomplete:
        status = Status::IncompleteWeek;
        break;
      case WorklogController::CommitResult::TooOld:
        status = Status::WeekTooOld;
        break;
      case WorklogController::CommitResult::StorageError:
        status = Status::StorageError;
        break;
    }
    SendResponse(connectionHandle, opcode, status);
    if (result == WorklogController::CommitResult::Ok) {
      systemTask.PushMessage(Pinetime::System::Messages::WorklogUpdated);
    }
    return 0;
  }

  if (opcode == Opcode::AbortWeek) {
    if (packetLength != 1) {
      SendResponse(connectionHandle, opcode, Status::MalformedPacket);
      return 0;
    }
    worklogController.AbortWeek();
    SendResponse(connectionHandle, opcode, Status::Ok);
    return 0;
  }

  return BLE_ATT_ERR_REQ_NOT_SUPPORTED;
}

void WorklogService::SendResponse(uint16_t connectionHandle, Opcode opcode, Status status) const {
  const std::array<uint8_t, 3> response = {0x80, static_cast<uint8_t>(opcode), static_cast<uint8_t>(status)};
  auto* buffer = ble_hs_mbuf_from_flat(response.data(), response.size());
  if (buffer == nullptr) {
    NRF_LOG_ERROR("[WLOG] Unable to allocate response buffer");
    return;
  }
  const auto result = ble_gattc_notify_custom(connectionHandle, responseHandle, buffer);
  if (result != 0) {
    NRF_LOG_ERROR("[WLOG] Unable to send response: %d", result);
  }
}

uint16_t WorklogService::ReadUint16(const uint8_t* data) {
  return static_cast<uint16_t>(data[0]) | (static_cast<uint16_t>(data[1]) << 8);
}

uint32_t WorklogService::ReadUint32(const uint8_t* data) {
  return static_cast<uint32_t>(data[0]) | (static_cast<uint32_t>(data[1]) << 8) | (static_cast<uint32_t>(data[2]) << 16) |
         (static_cast<uint32_t>(data[3]) << 24);
}
