// SPDX-FileCopyrightText: 2026 KnightArch
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once
#include "config.h"
#include "hal/IDisplay.h"
#include "Health.h"
#include "Clock.h"
#include "Storage.h"
#include "Buzzer.h"
#include "Light.h"
#include "Alerts.h"
#include "Buttons.h"
#include "Net.h"
#include "NtpCheck.h"

// Single global application context (defined in main.cpp).
struct App {
  IDisplay* disp = nullptr;
  Health health;
  Storage store;
  Clock clock;
  Buzzer buzzer;
  Light light;
  Alerts alerts;
  Buttons buttons;
  Net net;
  NtpCheck ntp;
};
extern App app;
