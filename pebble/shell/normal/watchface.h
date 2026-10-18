/* SPDX-FileCopyrightText: 2024 Google LLC */
/* SPDX-License-Identifier: Apache-2.0 */

#pragma once

#include <pbl/services/compositor/compositor.h>

#include <kernel/events.h>
#include <process_management/app_install_manager.h>

void watchface_init(void);

void watchface_handle_button_event(PebbleEvent *e);

void watchface_set_default_install_id(AppInstallId id);

//! The watchface to launch: the chosen one, or a fallback while it is missing.
AppInstallId watchface_get_default_install_id(void);

//! The watchface the user or the phone chose, even while it is missing.
AppInstallId watchface_get_chosen_install_id(void);

void watchface_launch_default(const CompositorTransition *animation);

void watchface_start_low_power(void);

void watchface_reset_click_manager(void);
