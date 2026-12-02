#include "calendar.h"

#include "../core/config.h"
#include "../cap/sniffer.h"
#include "../net/ap_sta.h"
#include "../ui/display.h"
#include "../ui/keys.h"
#include "../audio/sfx.h"

#include <M5Cardputer.h>
#include <time.h>

namespace CalendarMode {
namespace {

static bool s_running = false;
static bool s_ntpStarted = false;
static bool s_prevMonthWas = false;
static bool s_nextMonthWas = false;
static bool s_prevDayWas = false;
static bool s_nextDayWas = false;
static bool s_todayWas = false;
static bool s_escWas = false;
static int s_viewYear = 0;
static int s_viewMonth = 0;
static int s_selectedDay = 1;

static constexpr const char* MONTHS[] = {
    "JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE",
    "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"
};
static constexpr const char* WEEKDAYS[] = {"MO", "TU", "WE", "TH", "FR", "SA", "SU"};

static bool keyPressed(char key, bool& wasDown) {
    const bool down = M5Cardputer.Keyboard.isKeyPressed(key);
    const bool edge = down && !wasDown;
    wasDown = down;
    return edge;
}

static int daysInMonth(int year, int month) {
    static const uint8_t DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month < 0 || month >= 12) return 30;
    if (month == 1) {
        const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
        return leap ? 29 : 28;
    }
    return DAYS[month];
}

static const char* holidayName(int month, int day) {
    if (month == 0 && day == 7) return "CHRISTMAS";
    if (month == 0 && day <= 8) return "NEW YEAR HOLIDAYS";
    if (month == 1 && day == 23) return "DEFENDER DAY";
    if (month == 2 && day == 8) return "WOMEN'S DAY";
    if (month == 4 && day == 1) return "LABOUR DAY";
    if (month == 4 && day == 9) return "VICTORY DAY";
    if (month == 5 && day == 12) return "RUSSIA DAY";
    if (month == 10 && day == 4) return "UNITY DAY";
    return nullptr;
}

static bool currentLocalTime(struct tm& local, time_t& utcNow) {
    utcNow = time(nullptr);
    if (utcNow < 1700000000) return false;
    const int offsetHours = Config::gps().timezoneOffset;
    const time_t adjusted = utcNow + (time_t)offsetHours * 3600;
    return gmtime_r(&adjusted, &local) != nullptr;
}

static void shiftMonth(int delta) {
    s_viewMonth += delta;
    if (s_viewMonth < 0) {
        s_viewMonth = 11;
        --s_viewYear;
    } else if (s_viewMonth > 11) {
        s_viewMonth = 0;
        ++s_viewYear;
    }
    if (s_viewYear < 1970) s_viewYear = 1970;
    if (s_viewYear > 2099) s_viewYear = 2099;
    s_selectedDay = 1;
}

}  // namespace

void start() {
    s_running = true;
    s_ntpStarted = false;
    s_viewYear = 0;
    s_viewMonth = 0;
    s_selectedDay = 1;
    s_prevMonthWas = s_nextMonthWas = false;
    s_prevDayWas = s_nextDayWas = s_todayWas = false;
    s_escWas = keyEsc();
    if (Cap::isRunning()) Cap::stop();
}

void stop() {
    s_running = false;
}

bool isRunning() {
    return s_running;
}

void update() {
    if (!s_running) return;

    if (!s_ntpStarted && Net::staLinked()) {
        configTime(0, 0, "pool.ntp.org", "time.google.com");
        s_ntpStarted = true;
    }

    const bool esc = keyEsc();
    if (esc && !s_escWas) {
        stop();
        SFX::play(SFX::BACK_NAV);
        return;
    }
    s_escWas = esc;

    if (keyPressed('[', s_prevMonthWas)) shiftMonth(-1);
    if (keyPressed(']', s_nextMonthWas)) shiftMonth(1);
    if (keyPressed(',', s_prevDayWas) && s_selectedDay > 1) --s_selectedDay;
    if (keyPressed('.', s_nextDayWas) &&
        s_viewYear > 0 && s_selectedDay < daysInMonth(s_viewYear, s_viewMonth))
        ++s_selectedDay;
    if (keyPressed('t', s_todayWas)) {
        struct tm local{};
        time_t now;
        if (currentLocalTime(local, now)) {
            s_viewYear = local.tm_year + 1900;
            s_viewMonth = local.tm_mon;
            s_selectedDay = local.tm_mday;
        }
    }
}

void draw(M5Canvas& canvas) {
    canvas.fillSprite(UiStyle::BG);
    canvas.setTextSize(1);
    canvas.setTextWrap(false);
    canvas.setTextDatum(top_center);
    canvas.setTextColor(UiStyle::TITLE);

    struct tm local{};
    time_t now = 0;
    const bool timeValid = currentLocalTime(local, now);
    if (timeValid && s_viewYear == 0) {
        s_viewYear = local.tm_year + 1900;
        s_viewMonth = local.tm_mon;
        s_selectedDay = local.tm_mday;
    }

    if (!timeValid) {
        canvas.drawString("CALENDAR", DISPLAY_W / 2, 5);
        canvas.setTextColor(UiStyle::GOLD);
        canvas.drawString(Net::staLinked() ? "WAITING FOR NTP" : "CONNECT HOME WIFI",
                          DISPLAY_W / 2, 43);
        canvas.setTextColor(UiStyle::DIM);
        canvas.drawString("TIMEZONE: SET IN SET > GPS", DISPLAY_W / 2, 61);
        canvas.setTextDatum(top_left);
        return;
    }

    char timeText[8];
    snprintf(timeText, sizeof(timeText), "%02d:%02d", local.tm_hour, local.tm_min);
    canvas.setTextDatum(top_left);
    canvas.setTextColor(UiStyle::CYAN);
    canvas.drawString(timeText, 5, 3);
    canvas.setTextDatum(top_center);
    canvas.setTextColor(UiStyle::TITLE);
    char title[32];
    snprintf(title, sizeof(title), "%s %d", MONTHS[s_viewMonth], s_viewYear);
    canvas.drawString(title, DISPLAY_W / 2, 3);

    for (int col = 0; col < 7; ++col) {
        canvas.setTextColor(col >= 5 ? UiStyle::GOLD : UiStyle::DIM);
        canvas.drawString(WEEKDAYS[col], 18 + col * 34, 20);
    }

    struct tm first{};
    first.tm_year = s_viewYear - 1900;
    first.tm_mon = s_viewMonth;
    first.tm_mday = 1;
    first.tm_hour = 12;
    mktime(&first);
    const int offset = (first.tm_wday + 6) % 7;
    const int count = daysInMonth(s_viewYear, s_viewMonth);
    for (int day = 1; day <= count; ++day) {
        const int cell = offset + day - 1;
        const int col = cell % 7;
        const int row = cell / 7;
        const int x = 18 + col * 34;
        const int y = 29 + row * 10;
        const bool holiday = holidayName(s_viewMonth, day) != nullptr;
        const bool today = day == local.tm_mday &&
                           s_viewMonth == local.tm_mon &&
                           s_viewYear == local.tm_year + 1900;
        if (day == s_selectedDay) {
            canvas.fillRoundRect(x - 11, y - 1, 22, 9, 2, UiStyle::PINK);
            canvas.setTextColor(UiStyle::BG);
        } else {
            canvas.setTextColor((col >= 5 || holiday) ? UiStyle::GOLD : UiStyle::TEXT);
        }
        if (today) canvas.drawRoundRect(x - 12, y - 2, 24, 12, 2, UiStyle::CYAN);
        char dayText[3];
        snprintf(dayText, sizeof(dayText), "%d", day);
        canvas.drawString(dayText, x, y);
    }

    canvas.setTextDatum(top_left);
    canvas.setTextColor(UiStyle::DIM);
    char info[40];
    const char* holiday = holidayName(s_viewMonth, s_selectedDay);
    if (holiday) {
        snprintf(info, sizeof(info), "%02d/%02d/%04d  %s",
                 s_selectedDay, s_viewMonth + 1, s_viewYear, holiday);
    } else {
        snprintf(info, sizeof(info), "SELECTED: %02d/%02d/%04d",
                 s_selectedDay, s_viewMonth + 1, s_viewYear);
    }
    canvas.drawString(info, 5, MAIN_H - 13);
}

}  // namespace CalendarMode
