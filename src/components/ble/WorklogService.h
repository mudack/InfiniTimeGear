#pragma once

#include <cstdint>

#define min
#define max
#include <host/ble_gap.h>
#undef max
#undef min

#include "components/worklog/WorklogController.h"

namespace Pinetime {
  namespace System {
    class SystemTask;
  }

  namespace Controllers {
    class WorklogService {
    public:
      WorklogService(Pinetime::System::SystemTask& systemTask, WorklogController& worklogController);
      void Init();
      int OnAccess(uint16_t connectionHandle, uint16_t attributeHandle, ble_gatt_access_ctxt* context);

    private:
      enum class Opcode : uint8_t { BeginWeek = 0x01, SetDay = 0x02, CommitWeek = 0x03, AbortWeek = 0x04 };
      enum class Status : uint8_t {
        Ok = 0x00,
        MalformedPacket = 0x01,
        InvalidWeekOrDate = 0x02,
        InvalidTimeRange = 0x03,
        IncompleteWeek = 0x04,
        StorageError = 0x05,
        WeekTooOld = 0x07,
        NoUploadInProgress = 0x08,
      };

      static constexpr uint8_t protocolVersion = 1;
      static constexpr ble_uuid128_t serviceUuid {
        .u {.type = BLE_UUID_TYPE_128},
        .value = {0x10, 0x9B, 0xCD, 0xE1, 0xA2, 0x67, 0x3B, 0x9D, 0x6C, 0x4F, 0x1A, 0x7B, 0x00, 0x00, 0xF7, 0xA3}};
      static constexpr ble_uuid128_t controlPointUuid {
        .u {.type = BLE_UUID_TYPE_128},
        .value = {0x10, 0x9B, 0xCD, 0xE1, 0xA2, 0x67, 0x3B, 0x9D, 0x6C, 0x4F, 0x1A, 0x7B, 0x01, 0x00, 0xF7, 0xA3}};
      static constexpr ble_uuid128_t responseUuid {
        .u {.type = BLE_UUID_TYPE_128},
        .value = {0x10, 0x9B, 0xCD, 0xE1, 0xA2, 0x67, 0x3B, 0x9D, 0x6C, 0x4F, 0x1A, 0x7B, 0x02, 0x00, 0xF7, 0xA3}};
      static constexpr ble_uuid128_t infoUuid {
        .u {.type = BLE_UUID_TYPE_128},
        .value = {0x10, 0x9B, 0xCD, 0xE1, 0xA2, 0x67, 0x3B, 0x9D, 0x6C, 0x4F, 0x1A, 0x7B, 0x03, 0x00, 0xF7, 0xA3}};

      Pinetime::System::SystemTask& systemTask;
      WorklogController& worklogController;
      uint16_t controlPointHandle = 0;
      uint16_t responseHandle = 0;
      uint16_t infoHandle = 0;
      struct ble_gatt_chr_def characteristicDefinition[4];
      struct ble_gatt_svc_def serviceDefinition[2];

      bool IsAuthorized(uint16_t connectionHandle) const;
      int HandleControlPoint(uint16_t connectionHandle, os_mbuf* buffer);
      void SendResponse(uint16_t connectionHandle, Opcode opcode, Status status) const;
      static uint16_t ReadUint16(const uint8_t* data);
      static uint32_t ReadUint32(const uint8_t* data);
    };
  }
}
