#include <pebble.h>
#include "settings.h"

// Persistent storage key
#define SETTINGS_KEY 1

static ClaySettings settings;

ClaySettings getSettings()
{
  return settings;
}

// Save the settings to persistent storage
static void prv_save_settings() 
{
  persist_write_data(SETTINGS_KEY, &settings, sizeof(settings));
}

// Initialize the default settings
static void prv_default_settings() 
{
  settings.color = true;
  settings.HREnabled = false;
  settings.DateEnabled = true;
  settings.itis = true;
  settings.youare = true;
  settings.align = true;
  settings.roughly = true;
  settings.digital = true;
  settings.slider[0] = 120;
  settings.slider[1] = 100;
  settings.slider[2] = 80;
  settings.slider[3] = 60;
  settings.slider[4] = 40;
  strcpy(settings.label[0], "breathless");
  strcpy(settings.label[1], "over excited");
  strcpy(settings.label[2], "excited");
  strcpy(settings.label[3], "calm");
  strcpy(settings.label[4], "sleepy");
  strcpy(settings.label[5], "flatline");
}

// Read settings from persistent storage
static void prv_load_settings() 
{
  // Load the default settings
  prv_default_settings();
  // Read settings from persistent storage, if they exist
  persist_read_data(SETTINGS_KEY, &settings, sizeof(settings));
}

static void prv_inbox_received_handler(DictionaryIterator *iter, void *context) 
{
  Tuple *slider = dict_find(iter, MESSAGE_KEY_color);
  if (slider)
    settings.color = slider->value->uint8 > 0;
  
  slider = dict_find(iter, MESSAGE_KEY_hr);
  if (slider)
    settings.HREnabled = slider->value->uint8 > 0;
  
  slider = dict_find(iter, MESSAGE_KEY_date);
  if (slider)
    settings.DateEnabled = slider->value->uint8 > 0;
  
  slider = dict_find(iter, MESSAGE_KEY_itis);
  if (slider)
    settings.itis = slider->value->uint8 > 0;

  slider = dict_find(iter, MESSAGE_KEY_youare);
  if (slider)
    settings.youare = slider->value->uint8 > 0;

  slider = dict_find(iter, MESSAGE_KEY_align);
  if (slider)
    settings.align = slider->value->uint8 > 0;
  
  slider = dict_find(iter, MESSAGE_KEY_roughly);
  if (slider)
    settings.roughly = slider->value->uint8 > 0;
  
  slider = dict_find(iter, MESSAGE_KEY_digital);
  if (slider)
    settings.digital = slider->value->uint8 > 0;

  const uint32_t sliderKeys[] = 
  {
    MESSAGE_KEY_slider0,
    MESSAGE_KEY_slider1,
    MESSAGE_KEY_slider2,
    MESSAGE_KEY_slider3,
    MESSAGE_KEY_slider4
  };
  for (int i = 0; i < 5; i++)
  {
    slider = dict_find(iter, sliderKeys[i]);
    if (slider)
      settings.slider[i] = slider->value->int32;
  }
  
  const uint32_t labelKeys[] = 
  {
    MESSAGE_KEY_input0,
    MESSAGE_KEY_input1,
    MESSAGE_KEY_input2,
    MESSAGE_KEY_input3,
    MESSAGE_KEY_input4,
    MESSAGE_KEY_input5
  };
  for (int i = 0; i < 6; i++)
  {
    slider = dict_find(iter, labelKeys[i]);
    if (slider)
      strcpy(settings.label[i], slider->value->cstring);
  }
  
  prv_save_settings();
}

void prv_init(void) 
{
  // Open AppMessage connection
  app_message_register_inbox_received(prv_inbox_received_handler);
  app_message_open(256, 256);
}

void prv_load_settings_wrapper()
{
    prv_load_settings();
} 

