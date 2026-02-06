#ifndef DATES_H
#define DATES_H

time_t getNow();
void setDateTime(const char* dateTime);
unsigned long getCurrentTimestamp();
int getCurrentSeconds();
String getTodaysDateString();
String getTodaysWeekdayAndDate();

#endif // DATES_H
