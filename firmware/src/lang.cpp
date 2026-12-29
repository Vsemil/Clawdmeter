#include "ui_text.h"
#include <string.h>
#include <stdio.h>

// The language tables (ui_text.h). Pure data and lookups: no Arduino, so
// test_layout can size every panel for each language.

#define ELLIPSIS "\xE2\x80\xA6"
#define SPINNER  "\xE2\x9C\xBB "      // the status line's resting glyph
#define COUNT(a) (int)(sizeof(a) / sizeof((a)[0]))

static const char* const WORDS_EN[] = {
    "Accomplishing", "Elucidating", "Perusing",
    "Actioning", "Enchanting", "Philosophising",
    "Actualizing", "Envisioning", "Pondering",
    "Baking", "Finagling", "Pontificating",
    "Booping", "Flibbertigibbeting", "Processing",
    "Brewing", "Forging", "Puttering",
    "Calculating", "Forming", "Puzzling",
    "Cerebrating", "Frolicking", "Reticulating",
    "Channelling", "Generating", "Ruminating",
    "Churning", "Germinating", "Scheming",
    "Clauding", "Hatching", "Schlepping",
    "Coalescing", "Herding", "Shimmying",
    "Cogitating", "Honking", "Shucking",
    "Combobulating", "Hustling", "Simmering",
    "Computing", "Ideating", "Smooshing",
    "Concocting", "Imagining", "Spelunking",
    "Conjuring", "Incubating", "Spinning",
    "Considering", "Inferring", "Stewing",
    "Contemplating", "Jiving", "Sussing",
    "Cooking", "Manifesting", "Synthesizing",
    "Crafting", "Marinating", "Thinking",
    "Creating", "Meandering", "Tinkering",
    "Crunching", "Moseying", "Transmuting",
    "Deciphering", "Mulling", "Unfurling",
    "Deliberating", "Mustering", "Unravelling",
    "Determining", "Musing", "Vibing",
    "Discombobulating", "Noodling", "Wandering",
    "Divining", "Percolating", "Whirring",
    "Doing", "Wibbling",
    "Effecting", "Wizarding",
    "Working", "Wrangling",
};

static const char* const WORDS_RU[] = {
    "Вершит", "Проясняет", "Штудирует",
    "Действует", "Чарует", "Философствует",
    "Воплощает", "Прозревает", "Раздумывает",
    "Печёт", "Хитрит", "Вещает",
    "Бупает", "Балаболит", "Обрабатывает",
    "Варит", "Куёт", "Возится",
    "Считает", "Формирует", "Ломает голову",
    "Мозгует", "Резвится", "Ретикулирует",
    "Транслирует", "Генерирует", "Пережёвывает",
    "Взбивает", "Проращивает", "Замышляет",
    "Клодит", "Высиживает", "Тащит",
    "Сплавляет", "Пасёт", "Пританцовывает",
    "Кумекает", "Бибикает", "Лущит",
    "Комбобулирует", "Шустрит", "Томит",
    "Вычисляет", "Придумывает", "Мнёт",
    "Стряпает", "Воображает", "Копает вглубь",
    "Колдует", "Инкубирует", "Крутит",
    "Взвешивает", "Умозаключает", "Тушит",
    "Созерцает", "Джайвит", "Просекает",
    "Готовит", "Манифестирует", "Синтезирует",
    "Мастерит", "Маринует", "Думает",
    "Творит", "Петляет", "Ковыряется",
    "Хрустит", "Бредёт", "Трансмутирует",
    "Расшифровывает", "Обмозговывает", "Разворачивает",
    "Совещается", "Собирается", "Распутывает",
    "Определяет", "Грезит", "Вайбит",
    "Дискомбобулирует", "Наигрывает", "Блуждает",
    "Гадает", "Процеживает", "Жужжит",
    "Делает", "Колышется",
    "Осуществляет", "Волшебничает",
    "Работает", "Укрощает",
};

const UiText UI_TEXT_EN = {
    "en",
    "Usage",
    { "To pair", "hold the power button", "for 3 seconds, then release" },
    { "To pair", "hold the BOOT button", "for 3 seconds, then release" },
    { "To pair", "touch and hold here", "for 5 seconds" },
    { "Ready to pair", "choose Clawdmeter", "on your computer" },
    "keep holding...",
    { "Session", "Weekly", "Spending", "Period", "Codex" },
    { "5h", "7d", "Spend", "Period", "Codex" },
    { "Codex 5h", "Codex 7d" }, "Auto: ",
    { "Resets expire", "Resets", "" },
    { "No resets available", "None available", "None" },
    { "Expiry dates unknown", "Dates unknown", "---" },
    "+%d more", { "May 31", "Sep 30", "Nov 30", "Dec 31", "+9 more" },
    { "%sm", "%sh %sm", "%sd %sh" }, { "Resets in %s", "Resets in %s" },
    "Resets at %s", "Resets %s %s", "Resets %s (%s)", "Resets %s (%s %s)", "Not started",
    "Update firmware?", "Updating firmware", "Tap the screen to allow", "Press a button twice to allow",
    "Keep the board on", "Checking the firmware...", "Restarting...", "Update stopped", "%d s",
    "of spending limit", "Under pace", "On pace", "Over pace", "Resets %s",
    { "Resets in 23h 59m", "Resets in 6d 23h", "of spending limit" },
    { "Resets in 23h 59m", "Resets in 6d 23h", "of spending limit" },
    "Under pace - Resets May 30",
    "Resets May 30",
    "Waiting", "Listening", "Connected", "No data", "Stale", "Resting", "Volume %d%%",
    { "Log in again", "Token expired", "Rate limited", "No network", "Poll failed" },
    { SPINNER "Connected" ELLIPSIS, SPINNER "Listening" ELLIPSIS,
      SPINNER "Waiting" ELLIPSIS,   SPINNER "No data" ELLIPSIS,
      SPINNER "Stale" ELLIPSIS,     SPINNER "Resting" ELLIPSIS },
    { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" },
    { "", "Permission needed", "Question for you", "Waiting for you", "MCP request",
      "Done!", "Limit almost hit!", "Limits refreshed!", "Meeting soon!", "Meeting started!", "", "Check Claude Code" },
    WORDS_EN, COUNT(WORDS_EN),
};

const UiText UI_TEXT_RU = {
    "ru",
    "Лимиты",
    { "Сопряжение", "зажмите кнопку питания", "на 3 секунды и отпустите" },
    { "Сопряжение", "зажмите кнопку BOOT", "на 3 секунды и отпустите" },
    { "Сопряжение", "коснитесь и держите", "5 секунд" },
    { "Можно сопрягать", "выберите Clawdmeter", "на компьютере" },
    "держите дальше...",
    { "Сессия", "Неделя", "Расходы", "Период", "Codex" },
    { "5ч", "7д", "Расх.", "Пер.", "Codex" },
    { "Codex 5 ч", "Codex 7 д" }, "Авто: ",
    { "Сроки сбросов", "Сбросы", "" },
    { "Нет доступных сбросов", "Нет сбросов", "Нет" },
    { "Сроки сбросов неизвестны", "Сроки неизвестны", "---" },
    "Ещё %d", { "31 мая", "30 сен", "30 ноя", "31 дек", "Ещё 9" },
    { "%sм", "%sч %sм", "%sд %sч" }, { "До сброса %s", "Через %s" },
    "Сброс в %s", "Сброс %s %s", "Сброс %s (%s)", "Сброс %s (%s %s)", "Не начата",
    "Обновить прошивку?", "Обновление прошивки", "Коснитесь для подтверждения", "Нажмите кнопку дважды",
    "Не отключайте питание", "Проверка прошивки...", "Перезапуск...", "Обновление прервано", "%d с",
    "от лимита трат", "Ниже темпа", "В темпе", "Выше темпа", "Сброс %s",
    { "До сброса 23ч 59м", "До сброса 6д 23ч", "от лимита трат" },
    { "Через 23ч 59м", "Через 6д 23ч", "от лимита трат" },
    "Ниже темпа - Сброс 30 мая",
    "Сброс 30 мая",
    "Ожидание", "Слушает", "На связи", "Нет цифр", "Устарело", "Отдыхает", "Громкость %d%%",
    { "Войдите заново", "Обновите токен", "Лимит запросов", "Нет сети", "Сбой опроса" },
    { SPINNER "На связи" ELLIPSIS, SPINNER "Слушает" ELLIPSIS,
      SPINNER "Ожидание" ELLIPSIS,   SPINNER "Нет цифр" ELLIPSIS,
      SPINNER "Устарело" ELLIPSIS,  SPINNER "Отдыхает" ELLIPSIS },
    { "вс", "пн", "вт", "ср", "чт", "пт", "сб" },
    { "", "Нужно разрешение", "Вопрос к вам", "Клод ждёт ответа", "Запрос MCP",
      "Готово!", "Лимит близко!", "Лимиты обновились!", "Скоро встреча!", "Встреча началась!", "", "Проверьте Claude Code" },
    WORDS_RU, COUNT(WORDS_RU),
};

static const UiText* const ALL[] = { &UI_TEXT_EN, &UI_TEXT_RU };

const UiText* S = &UI_TEXT_EN;

const UiText* lang_find(const char* code) {
    if (!code || !*code) return nullptr;
    for (const UiText* t : ALL)
        if (!strcmp(code, t->code)) return t;
    return nullptr;
}

const char* lang_err_text(const char* code) {
    static const char* const CODES[5] = { "auth", "token", "rate", "net", "app" };
    for (int i = 0; i < 5; i++)
        if (code && !strcmp(code, CODES[i])) return S->st_err[i];
    return nullptr;
}

const char* lang_short_date(const char* wire, char* out, size_t capacity) {
    if (S != &UI_TEXT_RU) return wire;
    static const char* const en[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
    static const char* const ru[] = { "янв", "фев", "мар", "апр", "мая", "июн",
                                      "июл", "авг", "сен", "окт", "ноя", "дек" };
    const size_t n = strlen(wire);
    if ((n != 5 && n != 6) || wire[3] != ' ' || wire[4] < '0' || wire[4] > '9' ||
        (n == 6 && (wire[5] < '0' || wire[5] > '9'))) return wire;
    for (int i = 0; i < COUNT(en); i++) {
        if (strncmp(wire, en[i], 3) != 0) continue;
        snprintf(out, capacity, "%s %s", wire + 4, ru[i]);
        return out;
    }
    return wire;
}

void lang_select(const UiText* t) {
    if (t) S = t;
}
