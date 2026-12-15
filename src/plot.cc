// ****************************************************************************
//  plot.cc                                                       DB48X project
// ****************************************************************************
//
//   File Description:
//
//     Function and curve plotting
//
//
//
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

#include "plot.h"

#include "arithmetic.h"
#include "compare.h"
#include "equations.h"
#include "expression.h"
#include "functions.h"
#include "graphics.h"
#include "grob.h"
#include "program.h"
#include "stats.h"
#include "sysmenu.h"
#include "target.h"
#include "variables.h"


void draw_axes(const PlotParametersAccess &ppar)
// ----------------------------------------------------------------------------
//   Draw axes
// ----------------------------------------------------------------------------
{
    coord   w    = display_width();
    coord   h    = display_height();
    coord   x    = ppar.pixel_adjust(+ppar.xorigin, ppar.xmin, ppar.xmax, w);
    coord   y    = ppar.pixel_adjust(+ppar.yorigin, ppar.ymax, ppar.ymin, h);
    coord   tx   = ppar.size_adjust(+ppar.xticks, ppar.xmin, ppar.xmax, w);
    coord   ty   = ppar.size_adjust(+ppar.yticks, ppar.ymin, ppar.ymax, h);
    uint64_t pat = Settings.Foreground();

    DISPLAY(

        // Draw axes proper
        display.fill(0, y, w, y, pat);
        display.fill(x, 0, x, h, pat);

        // Draw tick marks
        if (tx > 0)
        {
            for (coord i = tx; x + i <= w; i += tx)
                display.fill(x + i, y - 2, x + i, y + 2, pat);
            for (coord i = tx; x - i >= 0; i += tx)
                display.fill(x - i, y - 2, x - i, y + 2, pat);
        }
        if (ty > 0)
        {
            for (coord i = ty; y + i <= h; i += ty)
                display.fill(x - 2, y + i, x + 2, y + i, pat);
            for (coord i = ty; y - i >= 0; i += ty)
                display.fill(x - 2, y - i, x + 2, y - i, pat);
        }

        // Draw arrows at end of axes
        for (uint i = 0; i < 4; i++)
        {
            display.fill(w - 3*(i+1), y - i, w - 3*i, y + i, pat);
            display.fill(x - i, 3*i, x + i, 3*(i+1), pat);
        });

    ui.draw_dirty(0, 0, w, h);
}


uint draw_data(array::iterator &it, array::iterator &end,
               algebraic_g &x, algebraic_g &y, size_t xcol, size_t ycol)
// ----------------------------------------------------------------------------
//   Fetch data from a stats array
// ----------------------------------------------------------------------------
{
    if (it == end)
        return 0;

    object_p data = *it++;
    if (data->is_real())
    {
        y = algebraic_p(data);
        if (xcol == 1 && ycol == 1) { x = y; return 2; }
        return 1;
    }
    else if (data->type() == object::ID_array)
    {
        array_p row = array_p(data);
        algebraic_g xx, yy;
        size_t col = 1;
        for (object_p cdata : *row)
        {
            if ((col == xcol || col == ycol) && !cdata->is_real())
                return 0;
            if (col == xcol)
                xx = algebraic_p(cdata);
            if (col == ycol)
                yy = algebraic_p(cdata);
            if ((xx || xcol == 0) && (yy || ycol == 0))
            {
                x = xx;
                y = yy;
                return xx && yy ? 2 : 1;
            }
            col++;
        }
    }
    return 0;
}


// The HOME-owned plot state contains { bitmap geometry entries }.  Each
// entry is an independent snapshot of the plotted object and its parameters.
// Keep this separate from EQ and user-created Pict graphics.
static object_p plot_variable(object::id name)
{
    directory *dir = rt.homedir();
    return dir ? dir->recall(object::static_object(name)) : nullptr;
}


static list_p plot_state()
{
    object_p obj = plot_variable(object::ID_PlotBitmap);
    list_p state = obj ? obj->as<list>() : nullptr;
    return state && state->items() == 3 ? state : nullptr;
}


grob_p retained_plot()
{
    list_g state = plot_state();
    object_p obj = state ? state->at(0) : plot_variable(object::ID_PlotBitmap);
    return obj && obj->type() == object::ID_bitmap ? grob_p(obj) : nullptr;
}


// Exact equality is the usual fast path. Numerically equal coordinate
// values (for example 10 and 10.0) must also preserve an existing plot.
static bool same_plot_geometry(list_g previous, list_r current)
{
    if (!previous || previous->items() != current->items())
        return false;
    if (previous->is_same_as(+current))
        return true;
    for (size_t i = 0; i < current->items(); ++i)
    {
        object_g a = previous->at(i), b = current->at(i);
        if (a->is_same_as(+b))
            continue;
        // The first eight fields are coordinate/axis values. Based-number
        // ticks are pixel distances, not numerically equivalent user units.
        if (i >= 8 || !a->is_real() || !b->is_real())
            return false;
        algebraic_g av = algebraic_p(+a), bv = algebraic_p(+b);
        if (algebraic::compare(av, bv) != 0)
            return false;
    }
    return true;
}


static list_p plot_geometry(const PlotParametersAccess &ppar)
{
    integer_g width = integer::make(Screen.width());
    integer_g height = integer::make(Screen.height());
    integer_g axes = integer::make(Settings.DrawPlotAxes() ? 1 : 0);
    integer_g background = integer::make(Settings.Background());
    return list::make(ppar.xmin, ppar.xmax, ppar.ymin, ppar.ymax,
                      ppar.xorigin, ppar.yorigin, ppar.xticks, ppar.yticks,
                      width, height, axes, background);
}


object::result draw_plot(object::id                  kind,
                         const PlotParametersAccess &ppar,
                         object_g                    to_plot,
                         size_t                      xcol = 1,
                         size_t                      ycol = 2,
                         uint                       *managed_refresh = nullptr)
// ----------------------------------------------------------------------------
//  Draw an equation that takes input from the stack
// ----------------------------------------------------------------------------
{
    object::result result = object::ERROR;
    coord          lx     = -1;
    coord          ly     = -1;
    bool           xyplot = kind == object::ID_Truth;
    const bool     managed = managed_refresh != nullptr;
    uint           start  = managed ? *managed_refresh : sys_current_ms();
    algebraic_g    min, max, step;
    object::id     dname;

    // The retained renderer supplies its own scoped canvas.
    if (managed && (rt.error() || !ppar.check_validity()))
    {
        if (!rt.error()) rt.invalid_ppar_error();
        return object::ERROR;
    }
    const size canvas_width = managed ? Screen.width() : display_width();

    // Select plotting parameters
    switch(kind)
    {
    default:
    case object::ID_Function:
    case object::ID_Truth:
        min = ppar.xmin;
        max = ppar.xmax;
        dname = object::ID_Equation;
        break;

    case object::ID_Polar:
    case object::ID_Parametric:
        min = ppar.imin;
        max = ppar.imax;
        dname = object::ID_Equation;
        break;

    case object::ID_Scatter:
    case object::ID_Bar:
    case object::ID_Histogram:
        min = ppar.xmin;
        max = ppar.xmax;
        dname = object::ID_StatsData;
        break;
    }

    // If the default resolution is zero, pick up a default resolution
    step = ppar.resolution;
    if (step->is_zero())
    {
        const uint stbins = Settings.StatsPlotBins();
        const uint xybins = Settings.XYPlotBins();
        uint       nbins   = xyplot                        ? xybins
                           : dname == object::ID_StatsData ? stbins
                                                           : canvas_width;
        step       = (max - min) / integer::make(nbins);
    }

    // If the resolution is a based number, it is a number of pixels
    else if (step->is_based())
    {
        size pixels = step->as_uint32(0, true);
        step = (max - min)
            * integer::make(pixels)
            / integer::make(canvas_width);
    }
    if (!step)
        return object::ERROR;
    if (managed && (step->is_zero() || step->is_negative()))
    {
        rt.invalid_ppar_error();
        return object::ERROR;
    }

    program_g       eq;
    array_g         data;
    array::iterator it, end;
    size            bar_width = 0, bar_skip = 0;
    size            bar_x = 0;
    coord           yzero = 0;

    if (dname == object::ID_Equation)
    {
        if (expression_p expr = expression::get(to_plot))
            to_plot = expr;
        if (!to_plot->is_program())
        {
            rt.invalid_equation_error();
            return object::ERROR;
        }
        eq = program_p(+to_plot);
    }
    else if (dname == object::ID_StatsData)
    {
        if (to_plot->type() != object::ID_array ||
            (managed && !to_plot->as<array>()->items()))
        {
            rt.invalid_plot_data_error();
            return object::ERROR;
        }

        // For Histogram mode: automatically bin the data
        if (kind == object::ID_Histogram)
        {
            array_g bins = to_plot->as<array>();
            if (!bins)
            {
                rt.type_error();
                return object::ERROR;
            }
            array_g outliers;
            if (!StatsAccess::frequency_bins(bins, 1,
                                             min, step, (max - min) / step,
                                             bins, outliers))
                return object::ERROR;
            data = bins;
            xcol = 0;
            ycol = 1;
        }
        else
        {
            // For Bar and Scatter: use data as-is
            data = array_p(+to_plot);
        }

        size width = canvas_width;
        size_t items = data->items();
        step = (max - min) / integer::make(items);
        bar_skip = items && items < width ? width / items : 1;

        // Make histogram bars closer than bar plot
        uint space = kind == object::ID_Histogram ? 1 : 2;
        bar_width = bar_skip > space ? bar_skip - space : bar_skip;
        it = data->begin();
        end = data->end();
    }

    algebraic_g      x = min;
    algebraic_g      y = ppar.ymin;
    save<symbol_g *> iref(expression::independent,
                          (symbol_g *) &ppar.independent);
    save<symbol_g *> dref(expression::dependent,
                          (symbol_g *) &ppar.dependent);
    settings::PrepareForFunctionEvaluation willEvaluateFunction;
    if (dname == object::ID_StatsData)
        yzero = ppar.pixel_y(integer::make(0));
    const bool started = ui.draw_graphics(false, managed);
    if (!managed && started && Settings.DrawPlotAxes())
        draw_axes(ppar);

    bool     split  = Settings.NoCurveFilling();
    size     lw     = Settings.LineWidth();
    uint64_t fg     = Settings.Foreground();
    uint64_t errbg  = Settings.PlotErrorBackground();
    coord    rx     = 0;
    coord    ry     = 0;

    if (xyplot)
    {
        uint        shift = 1;
        algebraic_g div   = integer::make(1ULL << shift);
        algebraic_g dx    = (ppar.xmax - ppar.xmin) / div;
        algebraic_g dy    = (ppar.ymax - ppar.ymin) / div;
        size        w     = 2*display_width();
        size        h     = 2*display_height();
        size        sx    = lw;
        size        sy    = lw;
        algebraic_g r;

        if (!split)
        {
            sx = ppar.size_adjust(+dx, ppar.xmin, ppar.xmax, w);
            sy = ppar.size_adjust(+dy, ppar.ymin, ppar.ymax, h);
        }

        x = ppar.xmin + dx;
        while (!program::interrupted())
        {

            // Incremental movement
            y = y + dy;
            if (algebraic::compare(y, ppar.ymax) >= 0)
            {
                y = ppar.ymin + dy;
                x = x + dx;

                if (algebraic::compare(x, ppar.xmax) >= 0)
                {
                    if (!sx && !sy)
                        break;
                    if (algebraic::compare(dx, step) < 0 ||
                        algebraic::compare(dy, step) < 0)
                        break;
                    shift++;
                    div = integer::make(1ULL << shift);
                    dx = (ppar.xmax - ppar.xmin) / div;
                    dy = (ppar.ymax - ppar.ymin) / div;
                    x = ppar.xmin + dx;
                    y = ppar.ymin + dy;
                    if (!split)
                    {
                        sx = ppar.size_adjust(+dx, ppar.xmin, ppar.xmax, w);
                        sy = ppar.size_adjust(+dy, ppar.ymin, ppar.ymax, h);
                    }
                }
            }
            if (!x || !y)
                return object::ERROR;
            rx = ppar.pixel_x(x);
            ry = ppar.pixel_y(y);
            r = algebraic::evaluate_function(eq, x, y);
            if (!r)
                return object::ERROR;

            // Compute color from returned value
            fg = color_pattern(r).bits;
            coord x1 = rx - sx/2;
            coord x2 = x1 + sx - 1;
            coord y1 = ry - sy/2;
            coord y2 = y1 + sy - 1;
            DISPLAY(display.fill(x1, y1, x2, y2, fg));

            uint end = sys_current_ms();
            if (end - start >= Settings.PlotRefreshRate())
            {
                ui.draw_dirty(0, 0, LCD_W-1, LCD_H-1);
                ui.refresh();
                start = sys_current_ms();
            }
        }
    }

    else while (!program::interrupted())
    {
        uint  dcount = 1;
        if (dname == object::ID_Equation)
        {
            y = algebraic::evaluate_function(eq, x);
        }
        else
        {
            if (it == end) break;
            dcount = draw_data(it, end, x, y, xcol, ycol);
            if (!dcount || (managed && kind == object::ID_Scatter && dcount != 2))
            {
                if (managed)
                {
                    rt.invalid_plot_data_error();
                    return object::ERROR;
                }
                break;
            }
        }

        if (y)
        {
            switch(kind)
            {
            default:
            case object::ID_Function:
                rx = ppar.pixel_x(x);
                ry = ppar.pixel_y(y);
                break;
            case object::ID_Polar:
            {
                algebraic_g i = rectangular::make(integer::make(0),
                                                  integer::make(1));
                y = y * exp::run(i * x);
            }
            // Fall-through
            case object::ID_Parametric:
                if (y->is_real())
                    y = rectangular::make(y, integer::make(0));
                if (y)
                {
                    if (algebraic_g cx = y->algebraic_child(0))
                        rx = ppar.pixel_x(cx);
                    if (algebraic_g cy = y->algebraic_child(1))
                        ry = ppar.pixel_y(cy);
                }
                break;

            case object::ID_Scatter:
            case object::ID_Bar:
            case object::ID_Histogram:
                rx = ppar.pixel_x(x);
                ry = ppar.pixel_y(y);
                break;
            }
        }

        if (y)
        {
            if (kind != object::ID_Bar && kind != object::ID_Histogram)
            {
                if (lx < 0 || split)
                {
                    lx = rx;
                    ly = ry;
                }
                DISPLAY(display.line(lx,ly,rx,ry, lw, fg));
            }
            else
            {
                lx = bar_x;
                ly = dcount == 1 ? yzero : rx;
                rx = lx + bar_width - 1;
                if (ry < ly)
                    std::swap(ly, ry);
                DISPLAY(display.fill(lx, ly, rx, ry, fg));
                bar_x += bar_skip;
            }
            ui.draw_dirty(lx, ly, rx, ry);
            lx = rx;
            ly = ry;
        }
        else
        {
            if (kind == object::ID_Function)
            {
                error_save ers;
                rt.clear_error();
                size dh = display_height();
                rx = ppar.pixel_x(x);
                ry = ppar.pixel_y(ppar.yorigin);
                if (ry < 0)
                    ry = 0;
                else if (ry >= coord(dh))
                    ry = dh - 1;
                rect r(rx, ry - LCD_H/32, rx, ry + LCD_H/32);
                DISPLAY(display.fill(r, errbg));
                ui.draw_dirty(r);
            }
            if (!rt.error())
                rt.invalid_function_error();
            uint64_t fg = Settings.Foreground();
            uint64_t bg = Settings.Background();
            DISPLAY(display.text(0, 0, rt.error(), ErrorFont, bg, fg));
            ui.draw_dirty(0, 0, LCD_W, ErrorFont->height());
            lx = ly = -1;
            rt.clear_error();
        }

        if (kind != object::ID_Scatter)
        {
            x = x + step;
            if (kind != object::ID_Bar && kind != object::ID_Histogram)
            {
                algebraic_g cmp = x > max;
                if (!cmp)
                    goto err;
                if (cmp->as_truth(false))
                    break;
            }
        }
        uint end = sys_current_ms();
        if (end - start >= Settings.PlotRefreshRate())
        {
            ui.draw_dirty(0, 0, LCD_W-1, LCD_H-1);
            ui.refresh();
            start = sys_current_ms();
        }
    }
    // The retained caller presents the completed composite once. Keep
    // the original standalone plotting path and its refreshes unchanged.
    if (managed)
        *managed_refresh = start;
    else
    {
        ui.draw_dirty(0, 0, LCD_W-1, LCD_H-1);
        ui.refresh();
    }
    result = managed && (program::halted || rt.error())
        ? object::ERROR : object::OK;

err:
    if (!managed)
        ui.refresh();
    return result;
}


object::result draw_plot(object::id                  kind,
                         const PlotParametersAccess &ppar,
                         object::id                  dname,
                         size_t                      xcol = 1,
                         size_t                      ycol = 2)
// ----------------------------------------------------------------------------
//  Plot from EQ or StatsData rather than from stack
// ----------------------------------------------------------------------------
{
    object_p name = command::static_object(dname);
    object_p to_plot = directory::recall_all(name, false);
    if (!to_plot)
    {
        if (dname == object::ID_Equation)
            rt.no_equation_error();
        else
            rt.no_data_error();
        return object::ERROR;
    }
    if (dname == object::ID_StatsData)
    {
        StatsAccess stats;
        xcol = stats.xcol;
        ycol = stats.ycol;
    }
    return draw_plot(kind, ppar, to_plot, xcol, ycol);
}


static object::result draw_plot(object::id type)
// ----------------------------------------------------------------------------
//   Draw the various kinds of plot
// ----------------------------------------------------------------------------
{
    if (object_g eq = rt.pop())
    {
        PlotParametersAccess ppar;
        return draw_plot(type, ppar, eq);
    }
    return object::ERROR;
}


COMMAND_BODY(Function)
// ----------------------------------------------------------------------------
//   Draw plot from function on the stack taking stack arguments
// ----------------------------------------------------------------------------
{
    return draw_plot(ID_Function);
}


COMMAND_BODY(Parametric)
// ----------------------------------------------------------------------------
//   Draw plot from function on the stack taking stack arguments
// ----------------------------------------------------------------------------
{
    return draw_plot(ID_Parametric);
}


COMMAND_BODY(Polar)
// ----------------------------------------------------------------------------
//   Draw polar plot from function on the stack
// ----------------------------------------------------------------------------
{
    return draw_plot(ID_Polar);
}


COMMAND_BODY(Truth)
// ----------------------------------------------------------------------------
//   Draw truth plot from function on the stack
// ----------------------------------------------------------------------------
{
    return draw_plot(ID_Truth);
}


COMMAND_BODY(Scatter)
// ----------------------------------------------------------------------------
//   Draw scatter plot from data on the stack
// ----------------------------------------------------------------------------
{
    return draw_plot(ID_Scatter);
}


COMMAND_BODY(Bar)
// ----------------------------------------------------------------------------
//   Draw bar plot from data on the stack
// ----------------------------------------------------------------------------
{
    return draw_plot(ID_Bar);
}


COMMAND_BODY(Histogram)
// ----------------------------------------------------------------------------
//   Draw histogram plot from data on the stack
// ----------------------------------------------------------------------------
{
    return draw_plot(ID_Histogram);
}


static object::result draw_current_plot()
// ----------------------------------------------------------------------------
//   Draw the current equation or statistics data using the existing engine.
// ----------------------------------------------------------------------------
{
    PlotParametersAccess ppar;
    using O = object;
    switch(ppar.type)
    {
    default:
    case O::ID_Function:
    case O::ID_Parametric:
    case O::ID_Polar:
    case O::ID_Truth:
        return draw_plot(ppar.type, ppar, O::ID_Equation);
    case O::ID_Scatter:
    case O::ID_Bar:
    case O::ID_Histogram:
        return draw_plot(ppar.type, ppar, O::ID_StatsData);
    }
}


COMMAND_BODY(Draw)
// ----------------------------------------------------------------------------
//   Preserve original DrawPlot command behavior for existing programs.
// ----------------------------------------------------------------------------
{
    return draw_current_plot();
}


// Capture the plotted object rather than retaining a reference to EQ.  The
// common display geometry is supplied at replay time; each entry keeps its
// own sampling parameters and monochrome drawing style.
static list_p plot_entry(const PlotParametersAccess &ppar, object_g input,
                         size_t xc, size_t yc, bool stats_style = false,
                         bool joined = false)
{
    using O = object;
    bool stats = ppar.type == O::ID_Scatter || ppar.type == O::ID_Bar ||
                 ppar.type == O::ID_Histogram;
    object_g kind = O::static_object(ppar.type);
    if (!input)
    {
        if (stats) rt.no_data_error();
        else rt.no_equation_error();
        return nullptr;
    }
    if (stats)
    {
        if (input->type() != O::ID_array || !input->as<array>()->items())
        {
            rt.invalid_plot_data_error();
            return nullptr;
        }
    }
    else
    {
        if (expression_p expr = expression::get(input))
            input = expr;
        if (!input->is_program())
        {
            rt.invalid_equation_error();
            return nullptr;
        }
    }
    integer_g xcol = integer::make(xc), ycol = integer::make(yc);
    integer_g fg = integer::make(Settings.Foreground());
    // Statistical markers and fitted curves use per-entry appearance, not
    // the user's global line-width or connecting-lines settings.
    integer_g lw = integer::make(stats_style ? (ppar.type == O::ID_Scatter && !joined ? 4 : 1)
                                             : Settings.LineWidth());
    integer_g split = integer::make(stats_style ? (ppar.type == O::ID_Scatter && !joined)
                                                : Settings.NoCurveFilling());
    integer_g sb = integer::make(Settings.StatsPlotBins());
    integer_g xb = integer::make(Settings.XYPlotBins());
    integer_g ebg = integer::make(Settings.PlotErrorBackground());
    return list::make(kind, input, ppar.independent, ppar.dependent,
                      ppar.imin, ppar.imax, ppar.resolution,
                      xcol, ycol, fg, lw, split, sb, xb, ebg);
}


static object::result replay_plot(list_g entry, const PlotParametersAccess &common,
                                  uint &refresh_start)
{
    using O = object;
    if (!entry || entry->items() != 15)
    {
        rt.invalid_plot_data_error();
        return O::ERROR;
    }
    PlotParametersAccess ppar = common;
    ppar.type = entry->at(0)->type();
    switch (ppar.type)
    {
    case O::ID_Function: case O::ID_Polar: case O::ID_Parametric:
    case O::ID_Truth: case O::ID_Scatter: case O::ID_Bar:
    case O::ID_Histogram: break;
    default:
        rt.invalid_plot_data_error();
        return O::ERROR;
    }
    object_g input = entry->at(1);
    ppar.independent = entry->at(2)->as<symbol>();
    ppar.dependent = entry->at(3)->as<symbol>();
    ppar.imin = entry->at(4)->as_algebraic();
    ppar.imax = entry->at(5)->as_algebraic();
    ppar.resolution = entry->at(6)->as_algebraic();
    uint xc = entry->at(7)->as_uint32(0, true);
    uint yc = entry->at(8)->as_uint32(0, true);
    settings::SaveForeground fg(entry->at(9)->as_uint64(0, true));
    settings::SaveLineWidth lw(entry->at(10)->as_uint32(1, true));
    settings::SaveNoCurveFilling split(entry->at(11)->as_uint32(0, true) != 0);
    settings::SaveStatsPlotBins sb(entry->at(12)->as_uint32(25, true));
    settings::SaveXYPlotBins xb(entry->at(13)->as_uint32(64, true));
    settings::SavePlotErrorBackground ebg(entry->at(14)->as_uint64(0, true));
    if (rt.error()) return O::ERROR;
    return draw_plot(ppar.type, ppar, input, xc, yc, &refresh_start);
}


static object::result retain_draw(const PlotParametersAccess &ppar,
                                  list_g entry, list_g curve = nullptr)
// ----------------------------------------------------------------------------
//   Render one or two new snapshots on the common retained canvas.
// ----------------------------------------------------------------------------
{
    using O = object;
    if (!rt.homedir())
    {
        rt.no_directory_error();
        return O::ERROR;
    }
    if (!entry || rt.error() || !ppar.check_validity())
    {
        if (!rt.error()) rt.invalid_ppar_error();
        return O::ERROR;
    }
    list_g geometry = plot_geometry(ppar);
    if (!geometry || rt.error()) return O::ERROR;

    list_g previous = plot_state();
    list_g entries = previous ? previous->at(2)->as<list>() : nullptr;
    list_g old_geometry = previous ? previous->at(1)->as<list>() : nullptr;
    grob_g old_picture = previous ? retained_plot() : nullptr;
    bool duplicate = false;
    if (entries)
        for (object_p item : *entries)
            if (item->is_same_as(+entry))
            {
                duplicate = true;
                break;
            }
    bool overlay = entries && old_picture && !duplicate && !curve &&
        old_picture->width() == Screen.width() &&
        old_picture->height() == Screen.height() &&
        same_plot_geometry(old_geometry, geometry);
    if (rt.error()) return O::ERROR;
    if (!entries)
        entries = list::make(entry);
    else if (!duplicate)
        entries = entries->append(object_p(+entry));
    if (!entries) return O::ERROR;
    if (curve)
    {
        bool present = false;
        for (object_p item : *entries)
            if (item->is_same_as(+curve)) { present = true; break; }
        if (!present) entries = entries->append(object_p(+curve));
        if (!entries) return O::ERROR;
    }

    // Render on a temporary bitmap. Commit bitmap and entries together only
    // after successful drawing, so cancel/error cannot discard old curves.
    grob_g picture = bitmap::make(Screen.width(), Screen.height());
    if (!picture) return O::ERROR;
    if (overlay)
    {
        size_t n = 0;
        byte_p src = old_picture->pixels(nullptr, nullptr, &n);
        byte_p dst = picture->pixels(nullptr, nullptr);
        memcpy((void *)dst, src, n);
    }
    else
    {
        auto pixels = picture->pixels();
        pixels.clip(pixels.area()).fill(grob::pattern(Settings.Background()));
    }
    {
        save<grob_g *> target(plot_display_target, &picture);
        ui.draw_graphics(false, true);
        if (!overlay && Settings.DrawPlotAxes()) draw_axes(ppar);
        uint refresh_start = sys_current_ms();
        if (overlay)
        {
            if (replay_plot(entry, ppar, refresh_start) != O::OK || program::halted || rt.error())
            {
                ui.show_graphics(false);
                return O::ERROR;
            }
        }
        else
        {
            for (object_p item : *entries)
            {
                list_g saved = item->as<list>();
                if (replay_plot(saved, ppar, refresh_start) != O::OK || program::halted || rt.error())
                {
                    ui.show_graphics(false);
                    return O::ERROR;
                }
            }
        }
        // Publish the final canvas with the rendering target still active.
        // Honor a cancellation received during the final refresh before
        // replacing the previously committed retained state.
        ui.refresh();
        if (program::halted || rt.error())
        {
            ui.show_graphics(false);
            return O::ERROR;
        }
        list_g state = list::make(picture, geometry, entries);
        if (!state || !rt.homedir()->store(O::static_object(O::ID_PlotBitmap), +state))
        {
            ui.show_graphics(false);
            return O::ERROR;
        }
    }
    return O::OK;
}


COMMAND_BODY(DrawRetained)
{
    if (!user_display_enable || plot_display_target)
        return draw_current_plot();
    PlotParametersAccess ppar;
    list_g entry;
    if (ppar.type == ID_Scatter || ppar.type == ID_Bar || ppar.type == ID_Histogram)
    {
        StatsAccess stats;
        if (!stats || (ppar.type == ID_Scatter && !stats.two_columns()))
            return ERROR;
        entry = plot_entry(ppar, +stats.data, stats.xcol, stats.ycol,
                           ppar.type == ID_Scatter);
    }
    else
        entry = plot_entry(ppar, directory::recall_all(static_object(ID_Equation), false), 1, 2);
    return retain_draw(ppar, entry);
}


// Interactive PLOT > Types uses the same retained canvas. Programmatic
// stack-based plots and explicit Pict drawing retain their legacy behavior.
object::result plot_menu_draw(object::id type)
{
    using O = object;
    if (!user_display_enable || plot_display_target || user_display())
        return draw_plot(type);
    if (!rt.args(1)) return O::ERROR;
    object_g input = rt.top();
    PlotParametersAccess ppar;
    ppar.type = type;
    size_t xc = 1, yc = 2;
    if (type == O::ID_Scatter)
    {
        StatsParameters::Access stats;
        xc = stats.xcol; yc = stats.ycol;
        size_t rows = 0, cols = 0;
        array_g data = input->as<array>();
        if (!data || !data->is_matrix(&rows, &cols, false) || !rows ||
            !xc || !yc || xc > cols || yc > cols)
        {
            rt.invalid_plot_data_error();
            return O::ERROR;
        }
    }
    list_g entry = plot_entry(ppar, input, xc, yc, type == O::ID_Scatter);
    if (!entry) return O::ERROR;
    // Preserve the old evaluation stack layout while drawing; restore input
    // if the managed operation fails. No extra persistent stack buffer.
    rt.drop();
    O::result result = retain_draw(ppar, entry);
    if (result != O::OK) rt.push(input);
    return result;
}


static bool autoscale(algebraic_g &min, algebraic_g &max,
                      algebraic_g &origin, algebraic_g &ticks)
// ----------------------------------------------------------------------------
//   Five percent margin; even constant data get a nonzero plotting range.
//   Axis origins/ticks follow the visible range to avoid off-screen loops.
// ----------------------------------------------------------------------------
{
    algebraic_g span = max - min;
    if (!span) return false;
    if (span->is_zero(false))
    {
        span = abs::evaluate(min);
        if (!span) return false;
        if (span->is_zero(false)) span = integer::make(1);
    }
    algebraic_g margin = span / integer::make(20);
    if (!margin || margin->is_zero(false)) return false;
    min = min - margin;
    max = max + margin;
    if (!min || !max) return false;
    if (algebraic::compare(origin, min) < 0 || algebraic::compare(origin, max) > 0)
        origin = min;
    ticks = (max - min) / integer::make(5);
    return ticks && !rt.error();
}


static object::result plot_statistics(bool fit, bool joined)
// ----------------------------------------------------------------------------
//   Plot current selected data, with optional freshly fitted curve, no EQ or
//   stack entry required. Both snapshots are retained on identical axes.
// ----------------------------------------------------------------------------
{
    using O = object;
    if (!user_display_enable || plot_display_target)
    {
        rt.invalid_plot_data_error();
        return O::ERROR;
    }
    StatsAccess stats;
    PlotParametersAccess ppar;
    algebraic_g xmin, xmax, ymin, ymax;
    if (!stats || !stats.bounds(xmin, xmax, ymin, ymax)) return O::ERROR;
    algebraic_g first_x = xmin;
    if (!autoscale(xmin, xmax, ppar.xorigin, ppar.xticks) ||
        !autoscale(ymin, ymax, ppar.yorigin, ppar.yticks)) return O::ERROR;
    if (fit && (stats.model == O::ID_LogarithmicFit || stats.model == O::ID_PowerFit) &&
        !first_x->is_negative(false) && !first_x->is_zero(false) &&
        (xmin->is_negative(false) || xmin->is_zero(false)))
    {
        xmin = first_x / integer::make(2);
        if (!xmin) return O::ERROR;
        ppar.xorigin = xmin;
        ppar.xticks = (xmax - xmin) / integer::make(5);
        if (!ppar.xticks) return O::ERROR;
    }
    ppar.xmin = xmin; ppar.xmax = xmax;
    ppar.ymin = ymin; ppar.ymax = ymax;
    // Keep the original plot type, resolution and independent symbol in PPAR.
    // The stored entries use their own type and function sampling parameters.
    PlotParametersAccess plot = ppar;
    plot.type = O::ID_Scatter;
    plot.resolution = integer::make(0);
    list_g points = plot_entry(plot, +stats.data, stats.xcol, stats.ycol, true, joined);
    if (!points) return O::ERROR;
    list_g curve;
    if (fit)
    {
        if (!stats.linear_regression()) return O::ERROR;
        algebraic_g formula = stats.regression_formula();
        if (!formula) return O::ERROR;
        plot.type = O::ID_Function;
        plot.independent = symbol::make("x");
        curve = plot_entry(plot, +formula, 1, 2, true);
        if (!curve) return O::ERROR;
    }
    // Save the automatically chosen geometry so a later Draw can rescale
    // every retained snapshot. Do not replace EQ or global line settings.
    O::result result = retain_draw(ppar, points, curve);
    if (result != O::OK) return result;
    return ppar.write() ? O::OK : O::ERROR;
}


COMMAND_BODY(StatsScatter) { return plot_statistics(false, false); }
COMMAND_BODY(StatsFitPlot) { return plot_statistics(true, false); }
COMMAND_BODY(StatsJoinPlot) { return plot_statistics(false, true); }


COMMAND_BODY(Drax)
// ----------------------------------------------------------------------------
//   Draw plot axes
// ----------------------------------------------------------------------------
{
    ui.draw_graphics();

    PlotParametersAccess ppar;
    draw_axes(ppar);
    ui.refresh();

    return OK;
}


COMMAND_BODY(ClrPlot)
// ----------------------------------------------------------------------------
//   Clear retained entries and their bitmap, preserving EQ and stack
// ----------------------------------------------------------------------------
{
    // Remove legacy geometry metadata, then the complete retained state.
    if (directory *dir = rt.homedir())
        dir->purge(object::static_object(ID_PlotGeometry), false);
    if (rt.error())
        return ERROR;
    if (directory *dir = rt.homedir())
        dir->purge(object::static_object(ID_PlotBitmap), false);
    if (rt.error())
        return ERROR;
    // Clearing retained plot state must not select or refresh a graphics view.
    return OK;
}


// Reserved names, following the existing Pict variable convention.
COMMAND_BODY(PlotBitmap)
{
    return rt.push(static_object(ID_PlotBitmap)) ? OK : ERROR;
}


COMMAND_BODY(PlotGeometry)
{
    return rt.push(static_object(ID_PlotGeometry)) ? OK : ERROR;
}
