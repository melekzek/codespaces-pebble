#include <pebble.h>
#include "settings.h"
#include "shortcuts.h"

// variables -----------------------------
static Window *s_window;
static TextLayer *s_text_lines[7];
static int prevMin;
static GFont lg_font[3];
static GFont sm_font;
static GFont huge_font;
static time_t lastTap;
static bool realTime;
static AppTimer *appTimer;

static char textCache[7][20];

// -----------------------------

static void setText(uint line, const char foo[])
{
  strcpy(textCache[line], foo);
  text_layer_set_text(s_text_lines[line], textCache[line]);
}

static void redraw_date(int day, int month) 
{
  ClaySettings settings = getSettings();
  if (!settings.DateEnabled)
    return;

  char* dateText = "                                ";
  if (realTime)
  {
    char day_text[3];
    snprintf(day_text, sizeof(day_text), "%02u", day);
    strcpy(dateText, "    ");
    strcat(dateText, MONTH[month]);
    strcat(dateText, " ");
    strcat(dateText, day_text);
    setText(DigitalDate, dateText);
  }
  else
  {
    int adjustedMonth = (month + 1) % 12;
    strcpy(dateText, VAGUE_SEASON[adjustedMonth % 3]);
    strcat(dateText, " ");
    strcat(dateText, SEASON[adjustedMonth / 4]);
    setText(Date, dateText);
  }
}

static void redraw_time(int tm_hour, int tm_min) 
{
  ClaySettings settings = getSettings();
  if (realTime)
  {
    for (int i = 0; i < 3; i++)
      text_layer_set_text(s_text_lines[i], "");
    
    char hour_text[3];
    char min_text[3];
    snprintf(hour_text, sizeof(hour_text), "%02u", tm_hour);
    snprintf(min_text, sizeof(min_text), "%02u", tm_min);
    char* digitalText = "                                ";
    strcpy(digitalText, hour_text);
    strcat(digitalText, ":");
    strcat(digitalText, min_text);
    setText(DigitalHour, digitalText);
  }
  else
  {
    const int min = (((tm_min + 2) % 60) / 5) * 5;
    // early exit to save battery
    // TODO: do I need to check hour ?
    if (prevMin == min)
      return;
    prevMin = min;
    bool preText = false;
    bool shiftHour = false;
    char* postText = "                                ";
    if (prevMin >= 55)
    {
      strcpy(postText, "almost");
    }
    else if (prevMin >= 45)
    {
      strcpy(postText, "quarter to");
    }
    else if (prevMin >= 40)
    {
      preText = true;
      strcpy(postText, "quarter to");
    }
    else if (prevMin >= 30)
    {
      strcpy(postText, "half past");
    }
    else if (prevMin >= 25)
    {
      preText = true;
      strcpy(postText, "half past");
    }
    else if (prevMin >= 15)
    {
      strcpy(postText, "quarter past");
    }
    else if (prevMin >= 10)
    {
      preText = true;
      strcpy(postText, "quarter past");
    }
    else
    {
      if (!settings.roughly)
        shiftHour = false; // true;
      else
        strcpy(postText, "roughly");
    }
    
    char* topline = "                 ";
    strcpy(topline, (settings.itis ? "it is " : ""));
    strcat(topline, (preText ? "almost" : ""));
    setText(ItIs, topline);
    if (!shiftHour)
    {
      setText(CenterHour, postText);
    }
    else
    {
      setText(BottomHour, "");
    }
    
    const int hour = tm_hour + (prevMin >= 40 || tm_min > 57 ? 1 : 0);
    setText((shiftHour) ? CenterHour : BottomHour, HOUR[hour%12]);
    setText(DigitalHour, "");
  }
  
  #if PBL_API_EXISTS(health_service_peek_current_value)
      char* hrText = "                                                               ";
      if (settings.HREnabled)
      {
        const HealthValue bpm = health_service_peek_current_value(HealthMetricHeartRateBPM);
        if (realTime)
        {
          char hr_text[10];
          const uint hr = bpm;
          snprintf(hr_text, sizeof(hr_text), "%u", hr);
          strcpy(hrText, hr_text);
          strcat(hrText, " bpm");
          setText(YouAre, "");
          setText(HrText, "");
          setText(DigitalHr, hrText);
        }
        else
        {
          int i = 0;
          for (; i < 5; i++)
          {
            if (bpm > settings.slider[i])
            {
              strcpy(hrText, settings.label[i]);
              break;
            }
          }
          if (i == 5)
            strcpy(hrText, settings.label[5]);
          
          setText(YouAre, (settings.youare) ? "you are" : "");
          setText(HrText, hrText);
          setText(DigitalHr, "");
        }
      }
      else
      {
        setText(YouAre, "");
        setText(HrText, "");
        setText(DigitalHr, "");
      }
  #else
      // {
      //   setText(YouAre, "");
      //   setText(HrText, "");
      //   setText(DigitalHr, "");
      // }
  #endif
}

static void handle_minute_tick(struct tm *tick_time, TimeUnits units_changed) 
{
  redraw_time(tick_time->tm_hour, tick_time->tm_min);
  redraw_date(tick_time->tm_mday, tick_time->tm_mon);
}

static TextLayer* setupTextLayer(const GRect* rect, const GFont* font)
{
  ClaySettings settings = getSettings();
  TextLayer* layer = text_layer_create(*rect);
	text_layer_set_text_color(layer, settings.color ? GColorBlack : GColorWhite);
  text_layer_set_background_color(layer, GColorClear);
  text_layer_set_text_alignment(layer, (settings.align) ? GTextAlignmentLeft : GTextAlignmentRight);
  text_layer_set_font(layer, *font);
  return layer;
}

static void load(Window* window) 
{
  Layer *window_layer = window_get_root_layer(window);
  const GRect bounds = layer_get_bounds(window_layer);
	
  const int totalHeight = 60;
  const int fontHeight = 24;
  lg_font[2] = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BALOO_26));
  lg_font[1] = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BALOO_22));
  lg_font[0] = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BALOO_20));  

  sm_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BALOO_14));
  huge_font = fonts_load_custom_font(resource_get_handle(RESOURCE_ID_FONT_BALOO_52));
  
  const int left = bounds.origin.x + 3;
  const int width = bounds.size.w - 6;
  ClaySettings settings = getSettings();
  window_set_background_color(s_window, settings.color ? GColorWhite : GColorBlack);
  const int heightVar = bounds.size.h/2 - totalHeight;
  // Create a text layer and set the text
  const GRect topTextRect = GRect(left, heightVar, width, fontHeight + 2);
	s_text_lines[ItIs] = setupTextLayer(&topTextRect, &lg_font[0]);
  
  // Create an "almost" layer and set the text
  const GRect almostTextRect = GRect(left, heightVar + fontHeight * 1.1, width, fontHeight + 2);
	s_text_lines[CenterHour] = setupTextLayer(&almostTextRect, &lg_font[1]);
  
  // Create a hour layer and set the text
  const GRect hourTextRect = GRect(left, heightVar + fontHeight * 2.2, width, fontHeight + 2 + 4);
	s_text_lines[BottomHour] = setupTextLayer(&hourTextRect, &lg_font[2]);
  
    // Create a hr layer and set the text
  const GRect hrTextRect = GRect(left, bounds.size.h * 0.8 - 14 , width, fontHeight);
	s_text_lines[YouAre] = setupTextLayer(&hrTextRect, &sm_font);
  
  const GRect youareTextRect = GRect(left, bounds.size.h * 0.8, width, fontHeight);
	s_text_lines[HrText] = setupTextLayer(&youareTextRect, &sm_font);
  
  const GRect digitTextRect = GRect(left, bounds.size.h * 0.2, width, 70);
	s_text_lines[DigitalHour] = setupTextLayer(&digitTextRect, &huge_font);
  
  const GRect digitHrRect = GRect(left, bounds.size.h * 0.8 - 14, width, fontHeight * 2.2);
	s_text_lines[DigitalHr] = setupTextLayer(&digitHrRect, &lg_font[2]);
  
  text_layer_set_text(s_text_lines[CenterHour], "vague text");
  text_layer_set_text(s_text_lines[BottomHour], "with hr");
  // text_layer_set_text(s_text_lines[YouAre], "and date");
  
	// Add the text layer to the window
  for (int i = 0; i < 7; i++)
	  layer_add_child(window_get_root_layer(window), text_layer_get_layer(s_text_lines[i]));
  
  prevMin = -1;
  lastTap = 0;
  realTime = false;
  appTimer = NULL;
}

static void unload(Window* window)
{
  	// Destroy the text layer
  for (int i = 0; i < 7; i++)
	  text_layer_destroy(s_text_lines[i]);
  
  for (int i = 0; i < 3; i++)
    fonts_unload_custom_font(lg_font[i]);
  fonts_unload_custom_font(sm_font);
  fonts_unload_custom_font(huge_font);
}

static void timerCallback(void *data)
{
  appTimer = NULL;
  realTime = false;
  lastTap = 0;
  prevMin = -1;
  const time_t currTap = time(NULL);
  struct tm* currTm = localtime(&currTap);
  redraw_time(currTm->tm_hour, currTm->tm_min);
  redraw_date(currTm->tm_mday, currTm->tm_mon);
}

static void accel_tap_handler(AccelAxisType axis, int32_t direction)
{
  const time_t currTap = time(NULL);
  const time_t secPassed = currTap - lastTap;    
  lastTap = currTap;
  ClaySettings settings = getSettings();
  if (secPassed < 2 && settings.digital)
  {
    if (appTimer)
    {
      app_timer_cancel(appTimer);
      appTimer = NULL;
    }
    realTime = !realTime;
    lastTap = 0;
    prevMin = -1;
    struct tm* currTm = localtime(&currTap);
    redraw_time(currTm->tm_hour, currTm->tm_min);
    redraw_date(currTm->tm_mday, currTm->tm_mon);
    
    // start timer to revert back to text
    if (realTime)
    {
      appTimer = app_timer_register(5000, timerCallback, NULL);
    }
  }
}

static void init(void)
{
  prv_load_settings_wrapper();
  tick_timer_service_subscribe(MONTH_UNIT | MINUTE_UNIT, &handle_minute_tick);
  accel_tap_service_subscribe(accel_tap_handler);
  
  // Create a window and get information about the window
	s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = load,
    .unload = unload,
  });
  window_stack_push(s_window, false /*animated*/);

  prv_init();
}

static void deinit(void)
{ 
  // Destroy the window
	window_destroy(s_window);
  accel_tap_service_unsubscribe();
  tick_timer_service_unsubscribe();
}

int main(void) {
	init();
	app_event_loop();
	deinit();
}
