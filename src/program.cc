// ****************************************************************************
//  program.cc                                                    DB48X project
// ****************************************************************************
//
//   File Description:
//
//     Implementation of RPL programs and blocks
//
//     Programs are lists with a special way to execute
//
//
//
//
//
// ****************************************************************************
//   (C) 2023 Christophe de Dinechin <christophe@dinechin.org>
//   This software is licensed under the terms outlined in LICENSE.txt
// ****************************************************************************
//   This file is part of DB48X.
//
//   DB48X is free software: you can redistribute it and/or modify
//   it under the terms outlined in the LICENSE.txt file
//
//   DB48X is distributed in the hope that it will be useful,
//   but WITHOUT ANY WARRANTY; without even the implied warranty of
//   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// ****************************************************************************

#include "program.h"

#include "array.h"
#include "dmcp.h"
#include "parser.h"
#include "settings.h"
#include "sysmenu.h"
#include "tag.h"
#include "tests.h"
#include "unit.h"
#include "util.h"
#include "variables.h"
#include "user_interface.h"
#include "file.h"
#include <stdio.h>
#include <string.h>


RECORDER(program, 16, "Program evaluation");



// ============================================================================
//
//    Program
//
// ============================================================================

EVAL_BODY(program)
// ----------------------------------------------------------------------------
//   Normal evaluation from a program places it on stack
// ----------------------------------------------------------------------------
{
    if (running)
        return rt.push(o) ? OK : ERROR;
    return o->run_program();
}


PARSE_BODY(program)
// ----------------------------------------------------------------------------
//    Try to parse this as a program
// ----------------------------------------------------------------------------
{
    return list_parse(ID_program, p, U'«', U'»');
}


RENDER_BODY(program)
// ----------------------------------------------------------------------------
//   Render the program into the given program buffer
// ----------------------------------------------------------------------------
{
    return o->list_render(r, U'«', U'»');
}


HELP_BODY(program)
// ----------------------------------------------------------------------------
//   Help topic for programs
// ----------------------------------------------------------------------------
{
    return utf8("Programs");
}


program_p program::parse(utf8 source, size_t size)
// ----------------------------------------------------------------------------
//   Parse a program without delimiters (e.g. command line)
// ----------------------------------------------------------------------------
{
    record(program, ">Parsing command line [%s]", source);
    parser p(source, size);
    result r = list_parse(ID_program, p, 0, 0);
    record(program, "<Command line [%s], end at %u, result %p",
           utf8(p.source), p.length, object_p(p.out));
    if (r != OK)
        return nullptr;
    object_p  obj  = p.out;
    if (!obj)
        return nullptr;
    program_p prog = obj->as<program>();
    return prog;
}


#if DM42 && FIRMWARE
#  pragma GCC push_options
#  pragma GCC optimize("-O3")
#endif // DM42 && FIRMWARE

object::result program::run(bool synchronous) const
// ----------------------------------------------------------------------------
//   Execute a program
// ----------------------------------------------------------------------------
{
    size_t   depth = rt.call_depth();
    bool     outer = depth == 0 && !running;
    size_t   size  = 0;
    object_p first = objects(&size);
    object_p end   = first + size;
    bool     expr  = type() == ID_expression;

    record(program, "Run %t (%p-%p) %+s",
           this, first, end, outer ? "outer" : "inner");

    if (!rt.run_push(first, end))
        return ERROR;
    if (outer || synchronous)
    {
        save<bool> salg(in_expression, expr);
        return run_loop(depth);
    }
    return OK;
}


object::result program::run(object_p obj, bool sync)
// ----------------------------------------------------------------------------
//    Run a program as top-level
// ----------------------------------------------------------------------------
{
    if (program_p prog = obj->as_program())
        return prog->run(sync);
    if (directory_p dir = obj->as<directory>())
        return dir->enter();
    return obj->evaluate();
}


object::result program::run(algebraic_p obj, bool sync)
// ----------------------------------------------------------------------------
//    Run a program as top-level as an algebraic
// ----------------------------------------------------------------------------
{
    if (program_p prog = obj->as_program())
    {
        settings::PrepareForProgramEvaluation nosave;
        return prog->run(sync);
    }
    if (directory_p dir = obj->as<directory>())
        return dir->enter();
    size_t depth = rt.call_depth();
    result ok    = object_p(obj)->evaluate();
    if (sync && ok == OK)
        ok = run_loop(depth);
    return ok;
}

#if DM42 && FIRMWARE
#  pragma GCC pop_options
#endif // DM42 && FIRMWARE


object::result program::run_loop(size_t depth)
// ----------------------------------------------------------------------------
//   Continue executing a program
// ----------------------------------------------------------------------------
//   The 'save_last_args' indicates if we save `LastArgs` at this level
{
    result   result    = OK;
    bool     outer     = depth == 0 && !running;
    bool     last_args = outer
        ? Settings.SaveLastArguments()
        : Settings.ProgramLastArguments();

    if (outer) power_stats_event(PowerProgram);
    save<bool> save_running(running, true);
    object_g   obj;

    while ((obj = rt.run_next(depth)))
    {
        if (interrupted())
        {
            obj->defer();
            if (ui.in_input())
            {
                halted = false;
            }
            else if (!halted)
            {
                result = ERROR;
                rt.interrupted_error().command(obj);
            }
            break;
        }
        if (last_args)
            rt.need_save();
        result = obj->evaluate();

        if (result != OK)
        {
            if (Settings.DebugOnError())
            {
                obj->defer();
                static_object(ID_DebugMenu)->evaluate();
            }
            else
            {
                while(rt.run_next(depth));
            }
            break;
        }

        if (stepping)
        {
            ui.draw_busy(U'›', Settings.SteppingIconForeground());
            halted = --stepping == 0;
        }
    }

    return result;
}


uint program::count_interrupted = 0;
uint program::last_interrupted = 0;
uint program::last_power_check = 1U << 31;

bool program::interrupted()
// ----------------------------------------------------------------------------
//   Return true if the current program must be interrupted
// ----------------------------------------------------------------------------
{
    if (count_interrupted++ < 32)
        return halted;

    count_interrupted = 0;
    reset_auto_off();
    uint now = program::read_time();
    if (now - last_power_check >= Settings.BatteryRefresh())
    {
        if (low_battery())
            power_off(false);
    }
    if (now - last_interrupted >= Settings.BusyIndicatorRefresh())
    {
        ui.draw_busy();
        last_interrupted = now;
    }
    while (!key_empty())
    {
        int tail = key_tail();
        if (tail == KEY_EXIT)
        {
            halted = true;
            stepping = 0;
            return true;
        }
#if SIMULATOR
        int key = key_pop();
        record(tests_rpl,
               "Program runner popped key %d, last=%d", key, last_key);
        if (key == tests::EXIT_PGM)
        {
            // Leave the simulator exit request for the main loop to process
            key_push(key);
            return true;
        }
        process_test_key(key);
#else
        key_pop();
#endif
    }
    return halted;
}


bool program::battery_low = false;
uint program::ticks = 0;
uint program::battery_voltage = 999;
uint program::power_voltage = 999;

bool program::low_battery()
// ----------------------------------------------------------------------------
//    Return true if we are running low on battery
// ----------------------------------------------------------------------------
//    Experimentatlly get_lowbat_state() is not reliable
//    Offer an adjustable "low battery" threshold
{
    uint now = program::read_time();
    if (now - last_power_check >= Settings.BatteryRefresh())
        read_battery();
    uint vlow = Settings.MinimumBatteryVoltage();
    return !animated() &&
        (battery_low || battery_voltage < vlow || power_voltage < vlow);
}



// CR-00006 v2: compact, passive interval summaries. No battery-powered writes.
namespace
{
enum power_state { battery_on, usb_on, powered_off };
enum power_flag : uint16_t
{
    usb_start=1, usb_end=2, off_power_seen=4, off_rtc_seen=8,
    clock_invalid=16, counter_saturated=32, low_battery_seen=64,
    off_rtc_enabled=128, off_rtc_seconds=256, static_labels=512,
    visible_seconds=1024, config_changed=2048, sdk_display=4096, program_context=8192
};
constexpr int unknown_age = 32767;
constexpr ularge origin_ms = 2451545ULL * 86400000ULL; // 2000-01-01, local RTC
struct power_record
{
    uint end_s2000, duration_ms, active_ms, returns, refresh_ms, periodic_ms;
    uint16_t counts[program::PowerEventCount];
    uint16_t mv_start, mv_end;
    int16_t age_start, age_end;
    uint16_t flags;
    uint8_t state, off_timers;
};
struct power_monitor
{
    ularge elapsed[3] = {}, active[3] = {}, wakes[3] = {};
    ularge since = 0, session = 0, interval_since = 0;
    ularge off_rtc_flags = 0, off_power_flags = 0;
    uint awake_since = 0, sample_low = 0;
    uint clock_errors = 0, last_mv = 0, min_mv = 0, max_mv = 0, supply_mv = 0;
    uint flags = 0, off_flags = 0, off_timers = 0;
    power_state state = powered_off;
    bool started = false, awake = false, sample_valid = false;
};
power_monitor pmon;
power_record interval = {};
constexpr uint history_capacity = 12;
power_record history[history_capacity];
uint history_head = 0, history_count = 0, pending_count = 0;
uint history_lost = 0, history_seq = 0, attempted_seq = 0;
static_assert(sizeof(power_record) <= 60, "Power history record exceeds budget");
static_assert(sizeof(pmon)+sizeof(interval)+sizeof(history)+8*sizeof(uint)+sizeof(bool) <= 1024,
              "CR-00006 exceeds its 1 KiB static RAM budget");

ularge power_wall_ms()
{
    dt_t d;
    tm_t t;
    rtc_read(&t, &d);
    return ularge(julian_day(&d))*86400000ULL +
        (uint(t.hour)*3600U + uint(t.min)*60U + uint(t.sec))*1000U + uint(t.csec)*10U;
}
void power_add(uint &value, uint delta)
{
    if (delta > ~0U-value) { value=~0U; interval.flags |= counter_saturated; }
    else value+=delta;
}
void power_count(program::power_event_kind event)
{
    if (pmon.started)
    {
        uint16_t &n=interval.counts[event];
        if (n != 65535) ++n;
        else interval.flags |= counter_saturated;
    }
}
void power_account_wall(ularge now)
{
    if (now >= pmon.since) pmon.elapsed[pmon.state] += now-pmon.since;
    else { ++pmon.clock_errors; interval.flags |= clock_invalid; }
    pmon.since=now;
}
void power_account_active(uint now)
{
    if (pmon.started && pmon.awake)
    {
        uint delta=now-pmon.awake_since;
        pmon.active[pmon.state]+=delta;
        power_add(interval.active_ms,delta);
    }
    pmon.awake_since=now;
}
void power_snapshot(ularge now, uint tick)
{
    if (pmon.started) { power_account_wall(now); power_account_active(tick); }
}
uint16_t power_configuration()
{
    return (Settings.StaticMenuLabels() ? static_labels : 0) |
           (Settings.ShowSeconds() ? visible_seconds : 0) |
           (Settings.DMCPDisplayRefresh() ? sdk_display : 0);
}
int16_t power_sample_age(ularge now, bool usb)
{
    if (usb || !pmon.sample_valid) return unknown_age;
    // The sample clock is the low word of the same RTC timestamp. Ages beyond
    // 9 hours are not useful for voltage comparisons. Treat them as unknown.
    uint age=(uint(now)-pmon.sample_low)/1000U;
    return age < uint(unknown_age) ? int16_t(age) : int16_t(unknown_age);
}
void power_begin_interval(ularge now, bool usb)
{
    interval=power_record{};
    pmon.interval_since=now;
    interval.state=uint8_t(pmon.state);
    interval.flags=power_configuration() | (usb ? usb_start : 0);
    if (program::running) interval.flags |= program_context;
    interval.age_start=power_sample_age(now,usb);
    interval.age_end=unknown_age;
    if (interval.age_start != unknown_age) interval.mv_start=uint16_t(pmon.last_mv);
}
void power_end_interval(ularge now, bool usb)
{
    if (!pmon.started) return;
    if (usb) interval.flags |= usb_end;
    if (program::running) interval.flags |= program_context;
    if ((interval.flags & (static_labels|visible_seconds|sdk_display)) != power_configuration())
        interval.flags |= config_changed;
    if (now < origin_ms || (now-origin_ms)/1000ULL > ~0U)
        interval.flags |= clock_invalid;
    else interval.end_s2000=uint((now-origin_ms)/1000ULL);
    if (now < pmon.interval_since || now-pmon.interval_since > ~0U)
        interval.flags |= clock_invalid;
    else interval.duration_ms=uint(now-pmon.interval_since);
    if (interval.active_ms > interval.duration_ms) interval.flags |= clock_invalid;
    interval.age_end=power_sample_age(now,usb);
    if (interval.age_end != unknown_age && !(interval.flags & clock_invalid))
        interval.mv_end=uint16_t(pmon.last_mv);
    else interval.age_end=unknown_age;
    // Keep newest complete intervals. Sequence gaps and the cumulative lost
    // count expose any unsaved records overwritten before USB export.
    if (pending_count==history_capacity) ++history_lost;
    history[history_head]=interval;
    history_head=(history_head+1)%history_capacity;
    if (history_count<history_capacity) ++history_count;
    if (pending_count<history_capacity) ++pending_count;
    ++history_seq;
}
void power_battery_sample(bool usb, uint mv)
{
    pmon.supply_mv=program::power_voltage;
    pmon.sample_valid=!usb && mv && mv!=999 && mv<10000;
    if (pmon.sample_valid)
    {
        pmon.last_mv=mv;
        pmon.sample_low=program::last_power_check;
        if (!pmon.min_mv || mv<pmon.min_mv) pmon.min_mv=mv;
        if (mv>pmon.max_mv) pmon.max_mv=mv;
    }
    if (!pmon.started || pmon.state==powered_off) return;
    if (pmon.state==battery_on && pmon.sample_valid && !interval.mv_start)
    {
        uint age=program::last_power_check-uint(pmon.interval_since);
        // An existing first reading just after an ON transition is usable.
        // Negative age means the sample was taken AFTER the boundary.
        if (age<=120000U)
        {
            interval.mv_start=uint16_t(mv);
            interval.age_start=-int16_t(age/1000U);
        }
    }
    if (!usb && program::battery_low) interval.flags |= low_battery_seen;
    if (pmon.state!=(usb?usb_on:battery_on))
        program::power_stats_state(false,usb);
    else if (!usb && uint(program::last_power_check-uint(pmon.interval_since))>=1800000U)
    {
        // Thirty-minute summaries only at existing battery reads, never by a new timer.
        ularge now=power_wall_ms();
        power_snapshot(now,sys_current_ms());
        power_end_interval(now,false);
        power_begin_interval(now,false);
    }
}
void power_decimal(char *dst, ularge n)
{
    char rev[24]; uint i=0;
    do { rev[i++]=char('0'+n%10); n/=10; } while(n);
    while(i) *dst++=rev[--i];
    *dst=0;
}
void power_time(char *dst, ularge ms)
{
    ularge s=ms/1000;
    if (s/3600>999999) { strcpy(dst,">999999h"); return; }
    snprintf(dst,24,"%u:%02u:%02u",uint(s/3600),uint(s/60%60),uint(s%60));
}
void power_cpu(char *dst, ularge active, ularge wall)
{
    if (!wall || active>wall) { strcpy(dst,"--"); return; }
    if (active>~0ULL/10000ULL) { active/=10000; wall/=10000; }
    uint bp=uint(active*10000ULL/wall);
    snprintf(dst,24,"%u.%02u%%",bp/100,bp%100);
}
void power_voltage(char *dst, uint mv)
{
    if (!mv || mv==999) strcpy(dst,"--");
    else snprintf(dst,24,"%u.%03uV",mv/1000,mv%1000);
}
const char power_csv_header[] =
    "session_jdn_ms,seq,end_s2000,state,duration_ms,active_ticks_ms,returns,refresh_ticks_ms,"
    "periodic,periodic_wall_ms,refresh_requests,unmarked_refresh,rtc_handled,keypresses,timer_redraws,"
    "header_redraws,show_waits,custom_header_evals,program_starts,rtc_redraw_deferred,mv_start,mv_end,age_start_s,age_end_s,"
    "flags,off_timers,lost\n";
uint power_csv_line(char *buf, uint size, const power_record &r, uint seq)
{
    char session[24]; power_decimal(session,pmon.session);
    int n=snprintf(buf,size,"%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%u,%u,%u\n",
        session,seq,r.end_s2000,uint(r.state),r.duration_ms,r.active_ms,r.returns,r.refresh_ms,
        uint(r.counts[program::PowerPeriodic]),r.periodic_ms,uint(r.counts[program::PowerRefresh]),
        uint(r.counts[program::PowerUnmarkedRefresh]),uint(r.counts[program::PowerRTC]),
        uint(r.counts[program::PowerKey]),uint(r.counts[program::PowerTimer]),
        uint(r.counts[program::PowerHeader]),uint(r.counts[program::PowerShowWait]),
        uint(r.counts[program::PowerCustomHeader]),uint(r.counts[program::PowerProgram]),
        uint(r.counts[program::PowerDeferred]),uint(r.mv_start),uint(r.mv_end),
        int(r.age_start),int(r.age_end),uint(r.flags),uint(r.off_timers),history_lost);
    return n>0 && uint(n)<size ? uint(n) : 0;
}
// Direct I/O only when the existing single-file abstraction is idle. Never
// bypass an open help/state/program file, or an active USB disk connection.
bool power_flush(bool manual)
{
    if (!pending_count) return true;
    if (!manual && attempted_seq==history_seq) return true;
    if (!pmon.started || pmon.state!=usb_on || !usb_powered() || !file::power_log_available()) return false;
#if SIMULATOR
    attempted_seq=history_seq;
    FILE *out=fopen("DB50X-power-v2.csv","ab+");
    if (!out) return false;
    bool ok=fseek(out,0,SEEK_END)==0;
    long size=ok?ftell(out):-1;
    ok=ok && size>=0;
    auto write=[&](const char *s,uint n){ return fwrite(s,1,n,out)==n; };
#else
    if (!sys_disk_ok() || usb_is_on() || sys_is_disk_write_enable()) return false;
    attempted_seq=history_seq;
    sys_disk_write_enable(1);
    int size=file_size("/DB50X-power-v2.csv");
    FIL out;
    FRESULT opened=f_open(&out,"/DB50X-power-v2.csv",FA_WRITE|FA_OPEN_APPEND);
    if (opened!=FR_OK) { sys_disk_write_enable(0); return false; }
    bool ok=true;
    auto write=[&](const char *s,uint n){ UINT bw=0; return f_write(&out,s,n,&bw)==FR_OK && bw==n; };
#endif
    if (ok && size<=0) ok=write(power_csv_header,sizeof(power_csv_header)-1);
    // A newline separates any partial row from a failed earlier append.
    if (ok && size>0) ok=write("\n",1);
    uint first=(history_head+history_capacity-pending_count)%history_capacity;
    for (uint i=0;ok && i<pending_count;++i)
    {
        if (!usb_powered()) { ok=false; break; }
        char line[320];
        uint n=power_csv_line(line,sizeof(line),history[(first+i)%history_capacity],history_seq-pending_count+1+i);
        ok=n && write(line,n);
    }
#if SIMULATOR
    ok=(fclose(out)==0) && ok;
#else
    ok=(f_close(&out)==FR_OK) && ok;
    sys_disk_write_enable(0);
#endif
    if (ok) pending_count=0;
    return ok;
}
} // namespace

void program::power_stats_state(bool off, bool usb)
{
    power_state next=off?powered_off:usb?usb_on:battery_on;
    if (pmon.started && pmon.state==next) return;
    ularge now=power_wall_ms();
    uint tick=sys_current_ms();
    if (pmon.started)
    {
        power_snapshot(now,tick);
        power_end_interval(now,usb);
    }
    else pmon.session=now;
    pmon.started=true;
    pmon.state=next;
    if (usb) pmon.sample_valid=false;
    pmon.since=now;
    pmon.awake=true;
    pmon.awake_since=tick;
    power_begin_interval(now,usb);
}
void program::power_stats_before_sleep(uint now)
{
    power_account_active(now);
    pmon.awake=false;
}
void program::power_stats_after_sleep(uint now,uint flags)
{
    if (pmon.started)
    {
        ++pmon.wakes[pmon.state];
        power_add(interval.returns,1);
        if (pmon.state==powered_off)
        {
            if (flags & STAT_CLK_WKUP_FLAG)
            {
                interval.flags |= off_rtc_seen;
                if (!(pmon.flags & STAT_CLK_WKUP_FLAG)) ++pmon.off_rtc_flags;
            }
            if (flags & STAT_POWER_CHANGE)
            {
                interval.flags |= off_power_seen;
                if (!(pmon.flags & STAT_POWER_CHANGE)) ++pmon.off_power_flags;
            }
        }
    }
    pmon.flags=flags;
    pmon.awake=pmon.started;
    pmon.awake_since=now;
}
void program::power_stats_off_context(uint flags,uint timers)
{
    pmon.flags=pmon.off_flags=flags;
    pmon.off_timers=timers;
    if (pmon.state==powered_off)
    {
        interval.off_timers=uint8_t(timers);
        if (flags & STAT_CLK_WKUP_ENABLE) interval.flags |= off_rtc_enabled;
        if (flags & STAT_CLK_WKUP_SECONDS) interval.flags |= off_rtc_seconds;
        if (flags & STAT_CLK_WKUP_FLAG) interval.flags |= off_rtc_seen;
        if (flags & STAT_POWER_CHANGE) interval.flags |= off_power_seen;
    }
}
void program::power_stats_event(power_event_kind event)
{
    power_count(event);
}
void program::power_stats_periodic(uint ms)
{
    if (!pmon.started) return;
    power_count(PowerPeriodic);
    power_add(interval.periodic_ms,ms);
}
void program::power_stats_refresh(uint ticks,bool marked)
{
    if (!pmon.started) return;
    power_count(PowerRefresh);
    if (!marked) power_count(PowerUnmarkedRefresh);
    power_add(interval.refresh_ms,ticks);
}
void program::power_stats_power_change()
{
    if (pmon.started && pmon.state==powered_off)
    {
        interval.flags |= off_power_seen;
        return;
    }
    power_stats_state(false,usb_powered());
}
#if SIMULATOR
void program::power_stats_resume()
{
    // The simulator clears STAT_OFF itself on sleep return. The ordinary
    // hardware wake path normally already closed the OFF interval.
    if (pmon.started && pmon.state==powered_off)
    {
        program::read_battery();
        power_stats_state(false,program::on_usb);
    }
}
#endif // SIMULATOR
void program::power_stats_flush()
{
    if (pmon.state==usb_on && pending_count && attempted_seq!=history_seq) power_flush(false);
}

uint program::read_battery()
// ----------------------------------------------------------------------------
//   Read battery information
// ----------------------------------------------------------------------------
{
    on_usb  = usb_powered();
    battery_low = get_lowbat_state();
    battery_voltage = get_vbat();
    power_voltage = read_power_voltage();
    last_power_check = program::read_time();
    power_battery_sample(on_usb, battery_voltage);
    return battery_voltage;
}


uint program::read_time()
// ----------------------------------------------------------------------------
//   Read real-time clock time
// ----------------------------------------------------------------------------
//   The sys_current_ms() function stops running when timers are off.
{
    dt_t date;
    tm_t time;
    rtc_read(&time, &date);
    int jd = julian_day(&date);
    // Intentional modulo-2^32 millisecond clock, with defined arithmetic.
    ticks = (uint(jd)*86400U + uint(time.hour)*3600U +
             uint(time.min)*60U + uint(time.sec))*1000U + uint(time.csec)*10U;
    return ticks;
}




// ============================================================================
//
//    Block
//
// ============================================================================

RENDER_BODY(block)
// ----------------------------------------------------------------------------
//   Render the program into the given program buffer
// ----------------------------------------------------------------------------
{
    return o->list_render(r, 0, 0);
}


EVAL_BODY(block)
// ----------------------------------------------------------------------------
//   Normal evaluation from a program places it on stack
// ----------------------------------------------------------------------------
{
    return o->run_program();
}



// ============================================================================
//
//   Debugging
//
// ============================================================================

bool   program::running       = false;
bool   program::halted        = false;
bool   program::on_usb        = true;
uint   program::stepping      = 0;


COMMAND_BODY(Halt)
// ----------------------------------------------------------------------------
//   Set the 'halted' flag to interrupt the program
// ----------------------------------------------------------------------------
{
    program::halted = true;
    program::stepping = 0;
    return OK;
}


COMMAND_BODY(Debug)
// ----------------------------------------------------------------------------
//   Take a program and evaluate it in halted mode
// ----------------------------------------------------------------------------
{
    if (object_p obj = rt.top())
    {
        if (program_p prog = obj->as_program())
        {
            settings::SaveDebugOnError doe(true);
            rt.pop();
            program::halted = true;
            program::stepping = 0;
            prog->run_program();
            return OK;
        }
        else
        {
            rt.type_error();
        }
    }
    return ERROR;
}


COMMAND_BODY(SingleStep)
// ----------------------------------------------------------------------------
//   Single step an instruction
// ----------------------------------------------------------------------------
{
    if (!rt.run_stepping())
    {
        rt.no_debugged_program_error();
        return ERROR;
    }

    settings::SaveDebugOnError doe(true);
    program::stepping = 1;
    program::halted = false;
    return program::run_loop(0);
}


COMMAND_BODY(StepOver)
// ----------------------------------------------------------------------------
//   Step over the next instruction
// ----------------------------------------------------------------------------
{
    if (!rt.run_stepping())
    {
        rt.no_debugged_program_error();
        return ERROR;
    }

    if (object_p next = rt.run_next(0))
    {
        settings::SaveDebugOnError doe(true);
        size_t depth = rt.call_depth();
        save<bool> no_halt(program::halted, false);
        if (!next->defer())
            return ERROR;
        return program::run_loop(depth);
    }
    return OK;
}


COMMAND_BODY(StepOut)
// ----------------------------------------------------------------------------
//   Step over the next instruction
// ----------------------------------------------------------------------------
{
    if (!rt.run_stepping())
    {
        rt.no_debugged_program_error();
        return ERROR;
    }

    settings::SaveDebugOnError doe(true);
    size_t depth = rt.call_depth();
    save<bool> no_halt(program::halted, false);
    return program::run_loop(depth > 2 ? depth - 2 : 0);
}


COMMAND_BODY(MultipleSteps)
// ----------------------------------------------------------------------------
//   Step multiple instructions
// ----------------------------------------------------------------------------
{
    if (!rt.run_stepping())
    {
        rt.no_debugged_program_error();
        return ERROR;
    }

    if (object_p obj = rt.top())
    {
        if (uint steps = obj->as_uint32(0, true))
        {
            settings::SaveDebugOnError doe(true);
            rt.pop();
            program::stepping = steps;
            program::halted = false;
            return program::run_loop(0);
        }
    }
    return ERROR;
}


COMMAND_BODY(Continue)
// ----------------------------------------------------------------------------
//   Resume execution of the current program
// ----------------------------------------------------------------------------
{
    settings::SaveDebugOnError doe(true);
    program::halted = false;
    program::stepping = 0;
    return program::run_loop(0);
}


COMMAND_BODY(Kill)
// ----------------------------------------------------------------------------
//   Kill program execution
// ----------------------------------------------------------------------------
{
    // Flush the current program
    while (rt.run_next(0));
    program::halted = false;
    program::stepping = 0;
    return OK;
}




// ============================================================================
//
//   Program statistics
//
// ============================================================================

ularge program::run_cycles         = 0;
ularge program::active_time        = 0;
ularge program::sleeping_time      = 0;
ularge program::display_time       = 0;
ularge program::stack_display_time = 0;
ularge program::refresh_time       = 0;

COMMAND_BODY(RuntimeStatistics)
// ----------------------------------------------------------------------------
//   Return runtime statistics
// ----------------------------------------------------------------------------
{
    algebraic_g ms = +symbol::make("ms");
    tag_g running =
        tag::make("Running",
                  unit::make(integer::make(program::active_time), ms));
    tag_g sleeping =
        tag::make("Sleeping",
                  unit::make(integer::make(program::sleeping_time), ms));
    tag_g display =
        tag::make("Display",
                  unit::make(integer::make(program::display_time), ms));
    tag_g stack =
        tag::make("Stack",
                  unit::make(integer::make(program::stack_display_time), ms));
    tag_g refresh =
        tag::make("Refresh",
                  unit::make(integer::make(program::refresh_time), ms));
    tag_g runcycles = tag::make("Runs", integer::make(program::run_cycles));

    if (running && sleeping && runcycles)
    {
        scribble scr;
        if (scr.append(running)  &&
            scr.append(sleeping) &&
            scr.append(display)  &&
            scr.append(stack)    &&
            scr.append(refresh)  &&
            scr.append(runcycles))
        {
            size_t sz = scr.growth();
            gcbytes data = scr.scratch();
            if (array_p a = rt.make<array>(ID_array, data, sz))
            {
                if (rt.push(a))
                {
                    if (Settings.RunStatsClearAfterRead())
                    {
                        program::active_time        = 0;
                        program::sleeping_time      = 0;
                        program::display_time       = 0;
                        program::stack_display_time = 0;
                        program::refresh_time       = 0;
                        program::run_cycles         = 0;
                    }
                    return OK;
                }
            }
        }
    }

    return  ERROR;
}




COMMAND_BODY(PowerStats)
// ----------------------------------------------------------------------------
//   Return a non-resetting snapshot of passive power diagnostics
// ----------------------------------------------------------------------------
{
    if (!pmon.started)
        program::power_stats_state(false, usb_powered());
    power_snapshot(power_wall_ms(), sys_current_ms());

    // Idle time is derived, not measured by the sleep timer.
    ularge bat_idle = pmon.elapsed[battery_on] > pmon.active[battery_on]
        ? pmon.elapsed[battery_on] - pmon.active[battery_on] : 0;
    ularge usb_idle = pmon.elapsed[usb_on] > pmon.active[usb_on]
        ? pmon.elapsed[usb_on] - pmon.active[usb_on] : 0;

    enum measurement { milliseconds, millivolts, count };
    struct reading { cstring name; ularge value; measurement kind; };
    const reading rows[] = {
        { "BatOn",   pmon.elapsed[battery_on], milliseconds },
        { "BatTicks",  pmon.active[battery_on], milliseconds },
        { "BatOther", bat_idle, milliseconds },
        { "BatRuns", pmon.wakes[battery_on], count },
        { "USBOn",   pmon.elapsed[usb_on], milliseconds },
        { "USBTicks",  pmon.active[usb_on], milliseconds },
        { "USBOther", usb_idle, milliseconds },
        { "USBRuns", pmon.wakes[usb_on], count },
        { "Off",     pmon.elapsed[powered_off], milliseconds },
        { "BattV",   pmon.last_mv, millivolts },
        { "MinV",    pmon.min_mv, millivolts },
        { "MaxV",    pmon.max_mv, millivolts },
        { "ClockErr", pmon.clock_errors, count },
        { "OffRuns", pmon.wakes[powered_off], count },
        { "OffRTCRises", pmon.off_rtc_flags, count },
        { "OffPwrRises", pmon.off_power_flags, count },
        { "OffTick", pmon.active[powered_off], milliseconds },
        { "SupplyV", pmon.supply_mv, millivolts },
        { "Status", pmon.flags, count },
        { "OffStatus", pmon.off_flags, count },
        { "OffTimers", pmon.off_timers, count },
        { "Pending", pending_count, count },
        { "Lost", history_lost, count }
    };

    algebraic_g ms = +symbol::make("ms");
    algebraic_g mv = +symbol::make("mV");
    if (!ms || !mv)
        return ERROR;

    scribble scr;
    for (const reading &r : rows)
    {
        algebraic_g value = integer::make(r.value);
        if (!value)
            return ERROR;
        if (r.kind == milliseconds)
            value = unit::make(value, ms);
        else if (r.kind == millivolts)
            value = unit::make(value, mv);
        if (!value)
            return ERROR;
        tag_g item = tag::make(r.name, value);
        if (!item || !scr.append(item))
            return ERROR;
    }
    size_t sz = scr.growth();
    gcbytes data = scr.scratch();
    if (array_p a = rt.make<array>(ID_array, data, sz))
        if (rt.push(a))
            return OK;
    return ERROR;
}


COMMAND_BODY(PowerView)
{
    if (!pmon.started) program::power_stats_state(false,usb_powered());
    power_snapshot(power_wall_ms(),sys_current_ms());
    char a[24],b[24],c[24],rows[8][44]; const char *lines[8];
    for (uint i=0;i<8;++i) lines[i]=rows[i];
    snprintf(rows[0],44,"POWER STATISTICS    %s",pmon.state==usb_on?"USB":"BAT");
    snprintf(rows[1],44,"%-11s %12s %12s",pmon.state==usb_on?"Usage USB":"Usage BAT","Battery","USB");
    power_time(a,pmon.elapsed[0]); power_time(b,pmon.elapsed[1]);
    snprintf(rows[2],44,"%-11s %12.12s %12.12s","On",a,b);
    power_time(a,pmon.active[0]); power_time(b,pmon.active[1]);
    snprintf(rows[3],44,"%-11s %12.12s %12.12s","Active tick",a,b);
    power_time(a,pmon.elapsed[0]>pmon.active[0]?pmon.elapsed[0]-pmon.active[0]:0);
    power_time(b,pmon.elapsed[1]>pmon.active[1]?pmon.elapsed[1]-pmon.active[1]:0);
    snprintf(rows[4],44,"%-11s %12.12s %12.12s","Other time",a,b);
    power_decimal(a,pmon.wakes[0]); power_decimal(b,pmon.wakes[1]);
    snprintf(rows[5],44,"%-11s %12.12s %12.12s","Returns",a,b);
    power_time(a,pmon.elapsed[2]); power_cpu(b,pmon.active[0],pmon.elapsed[0]);
    power_cpu(c,pmon.active[1],pmon.elapsed[1]);
    snprintf(rows[6],44,"Off %.13s Ticks %.7s/%.7s",a,b,c);
    power_voltage(a,pmon.last_mv); power_voltage(b,pmon.min_mv); power_voltage(c,pmon.max_mv);
    snprintf(rows[7],44,"V %.7s/%.7s/%.7s E %.8u",a,b,c,pmon.clock_errors);
    return ui.draw_power_report(8,lines) ? OK : ERROR;
}

COMMAND_BODY(PowerDiag)
{
    power_snapshot(power_wall_ms(),sys_current_ms());
    char rows[8][44],a[24]; const char *lines[8];
    for (uint i=0;i<8;++i) lines[i]=rows[i];
    snprintf(rows[0],44,"POWER DIAGNOSTICS (DB50X)");
    power_decimal(a,pmon.wakes[2]); snprintf(rows[1],44,"Off returns: %.20s",a);
    power_decimal(a,pmon.off_rtc_flags); snprintf(rows[2],44,"Off RTC flag rises: %.20s",a);
    power_decimal(a,pmon.off_power_flags); snprintf(rows[3],44,"Off power flag rises: %.18s",a);
    power_time(a,pmon.active[2]); snprintf(rows[4],44,"Off ticks %.13s Timers %x",a,pmon.off_timers);
    snprintf(rows[5],44,"Interval periodics %u refresh %u",uint(interval.counts[program::PowerPeriodic]),uint(interval.counts[program::PowerRefresh]));
    snprintf(rows[6],44,"Unmarked %u header %u",uint(interval.counts[program::PowerUnmarkedRefresh]),uint(interval.counts[program::PowerHeader]));
    snprintf(rows[7],44,"Pending %u Lost %u",pending_count,history_lost);
    return ui.draw_power_report(8,lines) ? OK : ERROR;
}

COMMAND_BODY(PowerHistory)
{
    char rows[8][44],a[24],b[24],c[24]; const char *lines[8];
    for (uint i=0;i<8;++i) lines[i]=rows[i];
    snprintf(rows[0],44,"HISTORY - recent intervals");
    snprintf(rows[1],44,"Pending %u Lost %u (USB saves)",pending_count,history_lost);
    const char *states[]={"BAT","USB","OFF"};
    for (uint i=0;i<5;++i)
    {
        if (i>=history_count) { rows[i+2][0]=0; continue; }
        const power_record &r=history[(history_head+history_capacity-1-i)%history_capacity];
        uint sec=r.end_s2000%86400U;
        power_time(a,r.duration_ms); power_voltage(b,r.mv_start); power_voltage(c,r.mv_end);
        const char *state=(r.state==powered_off && (r.flags & (usb_start|usb_end|off_power_seen)))?"OFF?":states[r.state];
        snprintf(rows[i+2],44,"%02u:%02u %-4s %.12s %.6s>%.6s",sec/3600,sec/60%60,state,a,b,c);
    }
    snprintf(rows[7],44,"CSV: DB50X-power-v2.csv (USB)");
    return ui.draw_power_report(8,lines) ? OK : ERROR;
}

COMMAND_BODY(PowerSave)
{
    if (!usb_powered()) { rt.error("USB power required to save power log"); return ERROR; }
    if (pmon.state!=usb_on) { rt.error("USB power state not ready"); return ERROR; }
    ularge now=power_wall_ms();
    power_snapshot(now,sys_current_ms());
    power_end_interval(now,true); power_begin_interval(now,true);
    if (power_flush(true)) return OK;
    rt.error("Power log write unavailable or failed; check USB disk mode");
    return ERROR;
}

COMMAND_BODY(PowerReset)
{
    if (!pmon.started) program::power_stats_state(false,usb_powered());
    ularge now=power_wall_ms(); uint tick=sys_current_ms();
    power_snapshot(now,tick);
    bool usb=usb_powered();
    power_end_interval(now,usb);
    for (uint i=0;i<3;++i) pmon.elapsed[i]=pmon.active[i]=pmon.wakes[i]=0;
    pmon.off_rtc_flags=pmon.off_power_flags=0;
    pmon.clock_errors=0; pmon.min_mv=pmon.max_mv=pmon.last_mv;
    pmon.since=now; pmon.awake_since=tick;
    power_begin_interval(now,usb);
    return OK;
}


// ============================================================================
//
//   Flight recorder control
//
// ============================================================================

static bool run_cstring_command(int (*fn)(cstring))
// ----------------------------------------------------------------------------
//  Shared code to run a C function taking a null-terminated string as input
// ----------------------------------------------------------------------------
{
    if (object_p config = object::strip(rt.top()))
    {
        if (text_p wanted = config->as<text>())
        {
            int result = fn(wanted->null_terminated_value());
            integer_p rc = integer::make(result);
            return rc && rt.top(rc);
        }
        rt.type_error();
    }
    return false;
}


static inline bool run_cstring_command(uint (*fn)(cstring))
// ----------------------------------------------------------------------------
//   We don't really care if function return unsigned
// ----------------------------------------------------------------------------
{
    return run_cstring_command((int (*)(cstring)) fn);
}


COMMAND_BODY(FlightRecorderConfigure)
// ----------------------------------------------------------------------------
//   Configure specific traces for the flight recorder
// ----------------------------------------------------------------------------
{
    return run_cstring_command(recorder_trace_set) ? OK : ERROR;
}


COMMAND_BODY(FlightRecorderDump)
// ----------------------------------------------------------------------------
//   Cause a flight recorder dump
// ----------------------------------------------------------------------------
{
    recorder_dump();
    return OK;
}


COMMAND_BODY(FlightRecorderDumpSome)
// ----------------------------------------------------------------------------
//   Cause a partial flight recorder dump
// ----------------------------------------------------------------------------
{
    return run_cstring_command(recorder_dump_for) ? OK : ERROR;
}
