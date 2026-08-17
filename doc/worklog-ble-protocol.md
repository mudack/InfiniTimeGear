# Worklog BLE protocol

This document is the source of truth for the Worklog protocol used by InifiniTimeGear and its future Android companion app. Any agreed protocol change must update this document and its changelog.

## Status

Protocol version: **1**

The protocol only uploads worklog data from Android to the watch. Reading stored worklog data back to Android is intentionally out of scope for version 1.

## Security

The Worklog Control Point accepts writes only from a bonded and encrypted BLE connection. The Android client must pair with the watch before synchronizing.

## GATT service

| Item | UUID | Properties |
| --- | --- | --- |
| Worklog service | `a3f70000-7b1a-4f6c-9d3b-67a2e1cd9b10` | Primary service |
| Control Point | `a3f70001-7b1a-4f6c-9d3b-67a2e1cd9b10` | Write with response, encrypted |
| Response | `a3f70002-7b1a-4f6c-9d3b-67a2e1cd9b10` | Notify |
| Info | `a3f70003-7b1a-4f6c-9d3b-67a2e1cd9b10` | Read |

Before uploading, the client must enable notifications on the Response characteristic.

All integer fields use unsigned little-endian encoding. Every Control Point packet is at most 13 bytes, so the protocol works with the default BLE ATT payload without MTU negotiation.

## Data model

```text
WorkWeekEntry
  isoYear: uint16
  isoWeek: uint8                 // ISO-8601 week, 1 through 53
  days[7]: WorkDayEntry          // Monday (0) through Sunday (6)

WorkDayEntry
  date: uint32                   // YYYYMMDD, for example 20260803
  hasWork: bool
  startMinutes: uint16           // minutes after midnight
  finishMinutes: uint16          // minutes after midnight
  breakMinutes: uint16
```

`totalMinutes` is derived by the watch as `finishMinutes - startMinutes - breakMinutes`; it is never transmitted or persisted independently.

Version 1 does not support night shifts. `finishMinutes` must be greater than `startMinutes` and both must fall within one calendar day.

## Info payload

Reading Info returns three bytes:

```text
[protocolVersion: uint8] [maxStoredWeeks: uint8] [daysPerWeek: uint8]
```

For version 1 the payload is `01 02 07`.

## Control Point commands

### Begin Week (`0x01`)

Starts a temporary upload. It does not alter persistent data.

```text
[0x01] [isoYear: uint16] [isoWeek: uint8]
```

Example for ISO week `2026-W32`:

```text
01 EA 07 20
```

### Set Day (`0x02`)

Adds or replaces one day in the temporary upload.

```text
[0x02] [dayIndex: uint8] [hasWork: uint8]
       [date: uint32] [startMinutes: uint16]
       [finishMinutes: uint16] [breakMinutes: uint16]
```

`dayIndex` ranges from `0` (Monday) to `6` (Sunday). `hasWork` is `0` or `1`. Empty days still need a valid date and should send zero for all time fields.

Example: Monday, 3 August 2026, 10:00–18:10 with a 45-minute break:

```text
02 00 01 53 2E 35 01 58 02 42 04 2D 00
```

### Commit Week (`0x03`)

Validates all seven staged days and stores the week atomically.

```text
[0x03]
```

The watch stores only the two newest ISO weeks. A received week older than the already stored previous week is rejected. A week with the same ISO year and week replaces its existing copy.

### Abort Week (`0x04`)

Discards the temporary upload without changing persistent data.

```text
[0x04]
```

## Response notifications

After every validly received command, the watch sends this notification through Response:

```text
[0x80] [originalOpcode: uint8] [status: uint8]
```

| Status | Meaning |
| --- | --- |
| `0x00` | OK |
| `0x01` | Malformed packet |
| `0x02` | Invalid ISO week or date |
| `0x03` | Invalid time range |
| `0x04` | Incomplete week |
| `0x05` | Storage error |
| `0x07` | Week is older than the two stored weeks |
| `0x08` | No upload is in progress |

The Android client should wait for `0x00` before sending the next command. On a disconnect or non-zero status, it should restart the upload with Begin Week.

An unbonded or unencrypted connection is rejected by the BLE GATT layer before a Control Point command is processed.

## Required Android upload sequence

```text
connect → pair/encrypt → enable Response notifications
→ Begin Week → Set Day × 7 → Commit Week
```

The Android application is the source of truth. It should upload the current and previous ISO weeks when synchronization is needed.

## Changelog

### Version 1

- Initial protocol.
- One-way upload only.
- Stores at most the two newest ISO weeks.
- No night-shift support.
