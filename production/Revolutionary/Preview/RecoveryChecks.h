#pragma once
// The hidden mode shares the exact App input handlers. No user profile or live saves are opened.
template <class Host> int recoveryChecks(Host &a, bool graphics)
{
    using namespace rev;
    using Phase = recovery::Phase;
    auto &g = a.g;
    auto tap = [&](int k) { a.key(k); };
    auto waitTicks = [&](int ticks) {
        for (int n = 0; n < ticks; ++n)
            a.progress(1. / Hz);
    };
    auto shot = [&](const wchar_t *path) { return !graphics || a.capture(path); };
    auto cycleSave = [&]() {
        const auto bytes = g.save();
        if (bytes.empty() || GetFileAttributesW(a.path.c_str()) != INVALID_FILE_ATTRIBUTES)
            return false;
        tap(VK_F5);
        if (a.notice != "Village saved.")
            return false;
        g.paused = !g.paused;
        tap(VK_F9);
        const bool ok = a.notice == "Village restored." && !a.journal && g.save() == bytes;
        return DeleteFileW(a.path.c_str()) && ok;
    };
    auto reset = [&](const Story &s) {
        g = s;
        a.title = a.journal = a.history = a.help = a.records = false;
        a.active = true;
        a.selected = 2;
        a.journalEvent = -1;
        a.remainder = 0;
        a.houses = 0;
        a.hud.buttons.clear();
        a.resetCamera();
        a.timer = 0;
        a.journalNotice.clear();
    };
    if (!a.smoke || a.path.empty())
        return 40;
    reset(Story{});
    a.title = true;
    tap(VK_RETURN);
    tap('1');
    tap('R');
    tap('N');
    tap('1');
    tap('N');
    tap('2');
    tap('N');
    tap('1');
    if (!g.recovery.enabled || g.page != 3 || a.modal())
        return 41;
    waitTicks(haul::Leg + 3);
    tap('N');
    tap('1');
    if (g.page != 4 || !g.hold)
        return 42;
    waitTicks(g.hold);
    const Story opening = g;
    tap('N');
    if (!a.journal || !ui::openingDecision(g) || !shot(L"recovery-opening.bmp"))
        return 43;
    if (graphics)
    {
        bool hit = false;
        for (auto btn : a.hud.buttons)
            if (btn.key == '2')
            {
                a.click(false, int((btn.x + btn.w / 2) * a.hud.scale), int((btn.y + btn.h / 2) * a.hud.scale));
                hit = true;
                break;
            }
        if (!hit)
            return 44;
    }
    else
        tap('2');
    if (!g.occupied() || g.recovery.event != 0 || !a.journal || !shot(L"recovery-withdrawal.bmp"))
        return 45;
    const int now = g.ticks;
    waitTicks(5);
    if (g.ticks != now || !cycleSave())
        return 46;
    const auto before = g.save();
    for (char k : std::string("1234RTHJLGXKV"))
        tap(k);
    if (g.save() != before)
        return 47;
    if (!a.journal)
        tap('N');
    for (int n = 0; n < 4; n++)
    {
        if (g.recovery.event != n || !a.journal)
            return 48;
        if (n == 2 && !shot(L"recovery-camp.bmp"))
            return 49;
        tap('2');
    }
    if (g.recovery.phase != Phase::Retake || !a.journal)
        return 50;
    tap('B');
    tap('C');
    waitTicks(15);
    tap('F');
    if (g.recovery.returning || g.recovery.returnTicks)
        return 51;
    tap('N');
    tap('B');
    tap('C');
    for (int i = 0; i < 70 * Hz && g.recovery.returnTicks < 2 * Hz; ++i)
        waitTicks(1);
    if (!g.recovery.returnTicks || !cycleSave() || !shot(L"recovery-return.bmp"))
        return 52;
    tap(VK_SPACE);
    const int held = g.recovery.returnTicks;
    waitTicks(10);
    if (held != g.recovery.returnTicks)
        return 53;
    tap(VK_SPACE);
    waitTicks(recovery::ReturnTicks);
    if (!a.journal || g.occupied() || g.recovery.event != 4 || !g.recovery.recovered)
        return 54;
    tap('1');
    if (g.recovery.event != 5 || !shot(L"recovery-repairs.bmp"))
        return 55;
    tap('2');
    if (!g.recovery.repairHold || a.journal)
        return 56;
    waitTicks(60);
    if (!cycleSave())
        return 57;
    waitTicks(g.recovery.repairHold);
    if (g.blocked || g.page != 5)
        return 58;
    tap('N');
    tap('2');
    if (g.page != 6)
        return 59;
    reset(opening);
    tap('B');
    tap('N');
    tap('1');
    if (!a.journal || g.occupied() || g.recovery.event != 0)
        return 60;
    tap('1');
    tap('1');
    if (g.recovery.phase != Phase::Retake)
        return 61;
    tap('B');
    waitTicks(45 * Hz);
    if (!a.journal || g.recovery.event != 4 || !g.recovery.recovered)
        return 70;
    tap('2');
    tap('1');
    if (g.recovery.phase != Phase::Complete || g.recovery.repairHold || g.blocked || g.page != 5)
        return 71;
    tap('O');
    if (!a.journal || !a.history)
        return 72;
    tap('N');
    if (a.journal || !cycleSave())
        return 73;
    reset(opening);
    tap('B');
    waitTicks(46 * Hz);
    if (!g.occupied() || !a.journal || g.recovery.event != 0)
        return 62;
    // Load a shortage fixture before evacuation. No extra goods are granted.
    reset(opening);
    g.pack.food = 0;
    tap('N');
    tap('2');
    if (!a.journal || g.recovery.event != 0)
        return 63;
    tap('1');
    if (g.recovery.event != 0 || a.journalNotice.empty())
        return 64;
    tap('3');
    tap('3');
    if (!g.canCampShift() || !shot(L"recovery-shortfall.bmp"))
        return 65;
    tap('3');
    waitTicks(5 * Hz);
    if (!g.recovery.shiftRemaining || !cycleSave())
        return 66;
    for (int id : g.recovery.shiftWorkers[0])
        if (id && !g.busy(id))
            return 67;
    tap(VK_TAB);
    if (g.officer && g.busy(g.officer))
        return 74;
    if (g.officer)
        tap(VK_TAB);
    waitTicks(g.recovery.shiftRemaining);
    if (!a.journal || g.recovery.event != 3)
        return 68;
    tap('3');
    waitTicks(recovery::ShiftTicks);
    if (g.recovery.phase != Phase::Retake || !a.journal)
        return 69;
    // An ALDER1 scratch slot can be resumed and upgraded without replacing that slot.
    reset(Story{});
    if (!a.persist())
        return 75;
    a.legacy = a.path;
    a.path += L".new-slot";
    if (GetFileAttributesW(a.path.c_str()) != INVALID_FILE_ATTRIBUTES)
        return 76;
    tap(VK_F9);
    if (!g.recovery.enabled || !cycleSave() || !DeleteFileW(a.legacy.c_str()))
        return 77;
    a.path = a.legacy;
    a.legacy.clear();
    return 0;
}
