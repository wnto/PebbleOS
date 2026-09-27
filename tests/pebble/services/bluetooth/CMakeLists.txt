# SPDX-FileCopyrightText: 2026 Core Devices LLC
# SPDX-License-Identifier: Apache-2.0

pbl_clar_test(test_ble_hrm
  SOURCES
    pebble/services/bluetooth/ble_hrm.c
    tests/fakes/fake_events.c
  DEFINES CONFIG_HRM
)

pbl_clar_test(test_local_addr
  SOURCES
    pebble/services/bluetooth/local_addr.c
)

pbl_clar_test(test_bluetooth_persistent_storage_prf
  SOURCES
    pebble/services/bluetooth/bluetooth_persistent_storage_prf.c
    pebble/services/shared_prf_storage/shared_prf_storage.c
    tests/fakes/fake_spi_flash.c
    tests/fakes/fake_events.c
  PLATFORMS emery
)

set(bluetooth_persistent_storage_sources
  pebble/services/bluetooth/bluetooth_persistent_storage_normal.c
  subsys/logging/hexdump.c
  tests/fakes/fake_shared_prf_storage.c
  tests/fakes/fake_events.c
  tests/fakes/fake_rtc.c
)

pbl_clar_test(test_bluetooth_persistent_storage
  MODULES settings
  SOURCES ${bluetooth_persistent_storage_sources}
  DEFINES CONFIG_BT_MAX_BLE_PAIRINGS=1
  OVERRIDES dummy_board bluetooth_persistent_storage_v2
)

pbl_clar_test(test_bluetooth_persistent_storage_multi
  SOURCE test_bluetooth_persistent_storage.c
  MODULES settings
  SOURCES ${bluetooth_persistent_storage_sources}
  DEFINES CONFIG_BT_MAX_BLE_PAIRINGS=2
  OVERRIDES dummy_board bluetooth_persistent_storage_v2
)
