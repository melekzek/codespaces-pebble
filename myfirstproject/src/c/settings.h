#pragma once
#include <pebble.h>

// Define our settings struct
typedef struct ClaySettings 
{
  bool color;
  bool HREnabled;
  bool DateEnabled;
  bool itis;
  bool youare;
  bool align;
  bool roughly;
  bool digital;
  int slider[5];
  char label[6][20];
} ClaySettings;

ClaySettings getSettings();

void prv_load_settings_wrapper();
void prv_init(void);