#pragma once

static const char* const HOUR[] = {
  "twelve",
  "one",
  "two",
  "three",
  "four",
  "five",
  "six",
  "seven",
  "eight",
  "nine",
  "ten",
  "eleven"
};

static const char* const VAGUE_SEASON[] = {
  "early",
  "mid",
  "late"
};

static const char* const SEASON[] = {
  "winter",
  "spring",
  "summer",
  "fall"
};

static const char* const MONTH[] = {
  "Jan",
  "Feb",
  "Mar",
  "Apr",
  "May",
  "Jun",
  "Jul",
  "Aug",
  "Sep",
  "Oct",
  "Nov",
  "Dec"
};

enum TextLine
{
  ItIs = 0,
  CenterHour = 1,
  BottomHour = 2,
  YouAre = 3,
  Date = 3,
  HrText = 4,
  DigitalHour = 5,
  DigitalHr = 6,
  DigitalDate = 6
};