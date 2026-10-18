/* SPDX-FileCopyrightText: 2026 The PebbleOS contributors */
/* SPDX-License-Identifier: Apache-2.0 */

#include <string.h>

#include <pbl/fs/fs.h>
#include <pbl/util/size.h>
#include <pbl/util/uuid.h>

#include <apps/system_app_ids.h>
#include <clar.h>
#include <process_management/app_install_manager.h>
#include <shell/normal/watchface.h>
#include <shell/prefs.h>
#include <shell/prefs_private.h>

// Fakes
////////////////////////////////////////////////////////////////
#include <fake_kernel_services_notifications.h>
#include <fake_pfs.h>
#include <fake_spi_flash.h>
#include <fake_sys_work.h>

// Stubs
////////////////////////////////////////////////////////////////
#include <stubs_dark_mode_updater.h>

void prefs_sync_init(void) {
}

void event_put(PebbleEvent *event) {
}

void language_pack_enable(bool enable) {
}

// Fake app registry: TicToc, Kickstart and a watchface from the phone
////////////////////////////////////////////////////////////////

#define TICTOC_ID     ((AppInstallId) - 69)
#define PHONE_FACE_ID ((AppInstallId)7)

typedef struct {
  AppInstallId id;
  Uuid uuid;
  ProcessType type;
  bool hidden;
  bool installed;
} FakeApp;

static FakeApp s_apps[3];

static void prv_reset_apps(void) {
  s_apps[0] = (FakeApp){TICTOC_ID, {0x69}, ProcessTypeWatchface, false, true};
  s_apps[1] = (FakeApp){APP_ID_KICKSTART, {0x98}, ProcessTypeWatchface, false, true};
  s_apps[2] = (FakeApp){PHONE_FACE_ID, {0x07}, ProcessTypeWatchface, false, true};
}

static FakeApp *prv_app(AppInstallId id) {
  for (unsigned int i = 0; i < ARRAY_LENGTH(s_apps); i++) {
    if (s_apps[i].installed && s_apps[i].id == id) {
      return &s_apps[i];
    }
  }
  return nullptr;
}

static void prv_fill_entry(const FakeApp *app, AppInstallEntry *entry) {
  *entry = (AppInstallEntry){
    .install_id = app->id,
    .uuid = app->uuid,
    .process_type = app->type,
    .visibility = app->hidden ? ProcessVisibilityHidden : ProcessVisibilityShown,
  };
}

AppInstallId app_install_get_id_for_uuid(const Uuid *uuid) {
  for (unsigned int i = 0; i < ARRAY_LENGTH(s_apps); i++) {
    if (s_apps[i].installed && uuid_equal(&s_apps[i].uuid, uuid)) {
      return s_apps[i].id;
    }
  }
  return INSTALL_ID_INVALID;
}

bool app_install_get_entry_for_install_id(AppInstallId install_id, AppInstallEntry *entry) {
  const FakeApp *app = prv_app(install_id);
  if (!app) {
    return false;
  }
  prv_fill_entry(app, entry);
  return true;
}

bool app_install_get_uuid_for_install_id(AppInstallId install_id, Uuid *uuid_out) {
  const FakeApp *app = prv_app(install_id);
  *uuid_out = app ? app->uuid : UUID_INVALID;
  return (app != nullptr);
}

void app_install_enumerate_entries(AppInstallEnumerateCb cb, void *data) {
  for (unsigned int i = 0; i < ARRAY_LENGTH(s_apps); i++) {
    if (!s_apps[i].installed) {
      continue;
    }
    AppInstallEntry entry;
    prv_fill_entry(&s_apps[i], &entry);
    if (!cb(&entry, data)) {
      return;
    }
  }
}

bool app_install_entry_is_watchface(const AppInstallEntry *entry) {
  return (entry->process_type == ProcessTypeWatchface);
}

bool app_install_entry_is_hidden(const AppInstallEntry *entry) {
  return (entry->visibility == ProcessVisibilityHidden);
}

static void prv_set_installed(AppInstallId id, bool installed) {
  for (unsigned int i = 0; i < ARRAY_LENGTH(s_apps); i++) {
    if (s_apps[i].id == id) {
      s_apps[i].installed = installed;
    }
  }
}

static Uuid prv_stored_choice(void) {
  Uuid uuid;
  const char *key = "watchface";
  cl_assert(prefs_private_read_backing((const uint8_t *)key, strlen(key) + 1, &uuid, sizeof(uuid)));
  return uuid;
}

// Tests
////////////////////////////////////////////////////////////////

void test_watchface_default__initialize(void) {
  fake_spi_flash_init(0, 0x1000000);
  fake_pfs_mount();
  prv_reset_apps();
  watchface_set_default_install_id(PHONE_FACE_ID);
}

void test_watchface_default__cleanup(void) {
}

void test_watchface_default__chosen(void) {
  cl_assert_equal_i(watchface_get_default_install_id(), PHONE_FACE_ID);
  cl_assert_equal_i(watchface_get_chosen_install_id(), PHONE_FACE_ID);
}

void test_watchface_default__missing_chosen_stays_chosen(void) {
  // The phone clears the app list, then sends it again.
  prv_set_installed(PHONE_FACE_ID, false);
  cl_assert_equal_i(watchface_get_default_install_id(), APP_ID_KICKSTART);
  const Uuid stored = prv_stored_choice();
  cl_assert(uuid_equal(&stored, &s_apps[2].uuid));

  prv_set_installed(PHONE_FACE_ID, true);
  cl_assert_equal_i(watchface_get_default_install_id(), PHONE_FACE_ID);
}

void test_watchface_default__unavailable_until_cleared(void) {
  watchface_set_default_unavailable(true);
  cl_assert_equal_i(watchface_get_default_install_id(), APP_ID_KICKSTART);
  cl_assert_equal_i(watchface_get_chosen_install_id(), PHONE_FACE_ID);

  watchface_set_default_unavailable(false);
  cl_assert_equal_i(watchface_get_default_install_id(), PHONE_FACE_ID);
}

void test_watchface_default__choosing_clears_unavailable(void) {
  watchface_set_default_unavailable(true);
  watchface_set_default_install_id(PHONE_FACE_ID);
  cl_assert_equal_i(watchface_get_default_install_id(), PHONE_FACE_ID);
}

void test_watchface_default__fallback_without_kickstart(void) {
  prv_set_installed(PHONE_FACE_ID, false);
  prv_set_installed(APP_ID_KICKSTART, false);
  cl_assert_equal_i(watchface_get_default_install_id(), TICTOC_ID);
}

void test_watchface_default__fallback_skips_hidden_kickstart(void) {
  prv_set_installed(PHONE_FACE_ID, false);
  s_apps[1].hidden = true;
  cl_assert_equal_i(watchface_get_default_install_id(), TICTOC_ID);
}

void test_watchface_default__nothing_chosen(void) {
  watchface_set_default_install_id(INSTALL_ID_INVALID);
  cl_assert_equal_i(watchface_get_default_install_id(), APP_ID_KICKSTART);
}
