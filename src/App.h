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
};
extern App app;
