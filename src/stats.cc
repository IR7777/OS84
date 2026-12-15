// ****************************************************************************
//  stats.cc                                                      DB48X project
// ****************************************************************************
//
//   File Description:
//
//     Implementation of statistics functions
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

#include "stats.h"

#include "arithmetic.h"
#include "bignum.h"
#include "compare.h"
#include "dmcp.h"
#include "expression.h"
#include "integer.h"
#include "program.h"
#include "recorder.h"
#include "tag.h"
#include "variables.h"


// ============================================================================
//
//   Stats parameters access
//
// ============================================================================

StatsParameters::Access::Access()
// ----------------------------------------------------------------------------
//   Default values
// ----------------------------------------------------------------------------
    : model(command::ID_LinearFit),
      xcol(1),
      ycol(2),
      intercept(integer::make(0)),
      slope(integer::make(0))
{
    parse(name());
}


StatsParameters::Access::~Access()
// ----------------------------------------------------------------------------
//   Save values on exit
// ----------------------------------------------------------------------------
{
    write();
}


object_p StatsParameters::Access::name()
// ----------------------------------------------------------------------------
//   Return the name for the variable
// ----------------------------------------------------------------------------
{
    return command::static_object(ID_StatsParameters);

}


bool StatsParameters::Access::parse(list_p parms)
// ----------------------------------------------------------------------------
//   Parse a stats parameters list
// ----------------------------------------------------------------------------
{
    if (!parms)
        return false;

    uint index = 0;
    object::id type;
    for (object_p obj: *parms)
    {
        bool valid = true;
        switch(index)
        {
        case 0:
        case 1:
            (index ? ycol : xcol) = obj->as_uint32(1, true);
            valid = !rt.error();
            break;
        case 2:
        case 3:
            valid = obj->is_real() || obj->is_complex();
            if (valid)
                (index == 2 ? intercept : slope) = algebraic_p(obj);
            break;
        case 4:
            type = obj->type();
            valid = (type >= object::ID_LinearFit &&
                     type <= object::ID_LogarithmicFit);
            if (valid)
                model = type;
            break;
        default:
            valid = false;
            break;
        }
        if (!valid)
        {
            rt.invalid_stats_parameters_error();
            return false;
        }
        index++;
    }
    return true;
}


bool StatsParameters::Access::parse(object_p name)
// ----------------------------------------------------------------------------
//   Parse stats parameters from a variable name
// ----------------------------------------------------------------------------
{
    if (object_p obj = directory::recall_all(name, false))
        if (list_p parms = obj->as<list>())
            return parse(parms);
    return false;
}


bool StatsParameters::Access::write(object_p name) const
// ----------------------------------------------------------------------------
//   Write stats parameters back to variable
// ----------------------------------------------------------------------------
{
    if (directory *dir = rt.variables(0))
    {
        integer_g xc = integer::make(xcol);
        integer_g yc = integer::make(ycol);
        object_g  m  = command::static_object(model);
        object_g par = list::make(xc, yc, intercept, slope, m);
        if (par)
            return dir->store(name, par);
    }
    return false;
}



// ============================================================================
//
//   Stats data access
//
// ============================================================================

StatsData::Access::Access()
// ----------------------------------------------------------------------------
//   Default values, load variable if it exists
// ----------------------------------------------------------------------------
    : data(), original_data(), columns(), rows()
{
    parse(name());
}


StatsData::Access::~Access()
// ----------------------------------------------------------------------------
//   Save values on exit
// ----------------------------------------------------------------------------
{
    write();
}


object_p StatsData::Access::name()
// ----------------------------------------------------------------------------
//   Return the name for the variable
// ----------------------------------------------------------------------------
{
    return command::static_object(ID_StatsData);
}


bool StatsData::Access::parse(array_p values)
// ----------------------------------------------------------------------------
//   Parse a stats data array
// ----------------------------------------------------------------------------
//   We want a rectangular data array with only numerical values
{
    if (!values)
        return false;

    columns = 0;
    rows    = 0;

    for (object_p row : *values)
    {
        if (array_p ra = row->as<array>())
        {
            size_t ccount = 0;
            for (object_p column : *ra)
            {
                ccount++;
                if (!column->is_real() && !column->is_complex())
                    goto err;
            }
            if (!ccount || (rows > 0 && columns != ccount))
                goto err;
            columns = ccount;
        }
        else
        {
            if (rows > 0 && columns != 1)
                goto err;
            if (!row->is_real() && !row->is_complex())
                goto err;
            columns = 1;
        }
        rows++;
    }

    data = values;
    return true;

err:
    rt.invalid_stats_data_error();
    return false;
}


bool StatsData::Access::parse(object_p name)
// ----------------------------------------------------------------------------
//   Parse stats data from a variable name
// ----------------------------------------------------------------------------
{
    if (object_p obj = directory::recall_all(name, false))
    {
        object::id oty = obj->type();
        if (oty == object::ID_text || oty == object::ID_symbol)
        {
            obj = directory::recall_all(obj, false);
            if (!obj)
                return false;
        }

        if (array_p values = obj->as<array>())
        {
            if (parse(values))
            {
                original_data = data;
                return true;
            }
        }
    }

    return false;
}


bool StatsData::Access::write(object_p name) const
// ----------------------------------------------------------------------------
//   Write statistical data to variable or disk
// ----------------------------------------------------------------------------
{
    if (data && +data != +original_data)
    {
        if (directory *dir = rt.variables(0))
        {
            if (object_p existing = dir->recall_all(name, false))
            {
                object::id nty = existing->type();
                if (nty == object::ID_text || nty == object::ID_symbol)
                    name = existing;
            }
            return dir->store(name, +data);
        }
    }
    return false;
}




// ============================================================================
//
//   Statistics data entry
//
// ============================================================================

COMMAND_BODY(AddData)
// ----------------------------------------------------------------------------
//   Add a vector, or collect the established number of scalar columns.
// ----------------------------------------------------------------------------
{
    StatsData::Access stats;
    if (rt.error())
        return ERROR;
    object_g value = rt.top();
    if (!value)
        return ERROR;
    size_t columns = 0, count = 1;
    if (array_g row = value->as<array>())
    {
        if (!rt.args(1)) return ERROR;
        for (object_p item : *row)
        {
            columns++;
            if (!item->is_real() && !item->is_complex())
            {
                rt.invalid_stats_data_error();
                return ERROR;
            }
        }
    }
    else
    {
        columns = count = stats.rows ? stats.columns : 1;
        if (!count || !rt.args(count))
            return ERROR;
        scribble scr;
        for (size_t i = count; i-- > 0;)
        {
            object_g item = rt.stack(i);
            if (!item || (!item->is_real() && !item->is_complex()))
            {
                rt.invalid_stats_data_error();
                return ERROR;
            }
            if (!scr.append(item))
                return ERROR;
        }
        value = array::make(ID_array, scr.scratch(), scr.growth());
        if (!value)
            return ERROR;
    }
    if (!columns || (stats.rows && columns != stats.columns))
    {
        rt.invalid_stats_data_error();
        return ERROR;
    }
    if (!stats.data)
        stats.data = array_p(array::make(ID_array, nullptr, 0));
    array_g added = stats.data ? stats.data->append(value) : nullptr;
    if (!added)
        return ERROR;
    stats.data = added;
    if (!stats.write())
    {
        stats.data = stats.original_data;
        return ERROR;
    }
    stats.original_data = stats.data;
    return rt.drop(count) ? OK : ERROR;
}


COMMAND_BODY(RemoveData)
// ----------------------------------------------------------------------------
//   Remove the last row, without changing data on allocation/store failure.
// ----------------------------------------------------------------------------
{
    StatsData::Access stats;
    if (!stats.rows || rt.error())
    {
        if (!rt.error()) rt.invalid_stats_data_error();
        return ERROR;
    }
    object_g removed = rt.clone(stats.data->at(stats.rows - 1));
    if (!removed) return ERROR;
    size_t sz = 0;
    object_p first = stats.data->objects(&sz);
    sz -= removed->size();
    array_g shorter = array_p(array::make(ID_array, byte_p(first), sz));
    if (!shorter || !rt.push(removed))
        return ERROR;
    stats.data = shorter;
    if (!stats.write())
    {
        stats.data = stats.original_data;
        rt.drop();
        return ERROR;
    }
    stats.original_data = stats.data;
    return OK;
}


COMMAND_BODY(RecallData)
// ----------------------------------------------------------------------------
//  Recall stats data
// ----------------------------------------------------------------------------
{
    StatsData::Access stats;
    if (stats.data)
        if (rt.push(+stats.data))
            return OK;
    return ERROR;
}



COMMAND_BODY(StoreData)
// ----------------------------------------------------------------------------
//   Store stats data
// ----------------------------------------------------------------------------
{
    if (object_g obj = rt.top())
    {
        id ty = obj->type();
        if (ty == ID_array)
        {
            StatsData::Access stats;
            if (stats.parse(array_p(+obj)))
            {
                rt.clear_error();
                if (+stats.data != +stats.original_data && !stats.write())
                {
                    stats.data = stats.original_data;
                    return ERROR;
                }
                stats.original_data = stats.data;
                return rt.drop() ? OK : ERROR;
            }
        }
        else if (ty == ID_text || ty == ID_symbol)
        {
            if (directory *dir = rt.variables(0))
            {
                if (dir->store(command::static_object(ID_StatsData), obj))
                {
                    rt.drop();
                    return OK;
                }
            }
        }
        else
        {
            rt.type_error();
        }
    }
    return ERROR;
}


COMMAND_BODY(ClearData)
// ----------------------------------------------------------------------------
//  Clear statistics data
// ----------------------------------------------------------------------------
{
    StatsData::Access stats;
    array_g empty = array_p(array::make(ID_array, nullptr, 0));
    if (!empty)
        return ERROR;
    rt.clear_error(); // An explicit clear also recovers malformed stored data.
    stats.data = empty;
    if (!stats.write())
    {
        stats.data = stats.original_data;
        return ERROR;
    }
    stats.original_data = stats.data;
    return OK;
}



// ============================================================================
//
//    Basic analysis of the data
//
// ============================================================================

algebraic_p StatsAccess::fit_transform(algebraic_r x, bool independent) const
// ----------------------------------------------------------------------------
//   Adjust data to be able to perform standard linear interpolation
// ----------------------------------------------------------------------------
//   There are four curve fitting models:
//   1. Linear fit:     y = a*x + b
//   2. Exp fit:        y = b * exp(a*x)
//   3. Log fit:        y = a * ln(x) + b
//   4. Power fit:      y = x ^ a * b
//
//   In order to find the best fit, data is adjusted during processing:
//   1. Linear fit:     no change
//   2. Exp fit:        ln(y) = a*x + ln(b)
//   3. Log fit:        y = a*ln(x) + b
//   4. Power fit:      ln(y) = a*ln(x) + ln(b)
{
    bool dolog = false;
    switch (model)
    {
    default:
    case object::ID_LinearFit:                                          break;
    case object::ID_ExponentialFit: dolog = !independent; break;
    case object::ID_LogarithmicFit: dolog = independent;  break;
    case object::ID_PowerFit:       dolog = true;         break;
    }
    if (dolog)
    {
        if (!x || !x->is_real() || x->is_zero(false) || x->is_negative(false))
        {
            rt.domain_error();
            return nullptr;
        }
        return ln::evaluate(x);
    }
    return x;
}


algebraic_p StatsAccess::num_rows() const
// ----------------------------------------------------------------------------
//   Return number of rows
// ----------------------------------------------------------------------------
{
    return integer::make(rows);
}


algebraic_p StatsAccess::sum(sum_fn op, bool independent) const
// ----------------------------------------------------------------------------
//   Run a sum on the selected independent or dependent column.
// ----------------------------------------------------------------------------
{
    cleaner purge;
    algebraic_g s = integer::make(0), x;
    size_t col = independent ? xcol : ycol;
    for (object_g row : *data)
    {
        object_p item = row;
        if (array_p a = row->as<array>())
            item = a->at(col - 1);
        else if (col != 1)
            item = nullptr;
        if (!item || (!item->is_real() && !item->is_complex()))
        {
            rt.invalid_stats_data_error();
            return nullptr;
        }
        x = algebraic_p(item);
        x = fit_transform(x, independent);
        if (!x || !(s = op(s, x))) return nullptr;
    }
    return purge(s);
}


algebraic_p StatsAccess::sum(sxy_fn op) const
// ----------------------------------------------------------------------------
//   Run a sum on the selected pair; reuse the common row reader.
// ----------------------------------------------------------------------------
{
    cleaner purge;
    algebraic_g s = integer::make(0), x, y;
    for (object_g row : *data)
    {
        if (!pair(row, x, y)) return nullptr;
        x = fit_transform(x, true);
        y = fit_transform(y, false);
        if (!x || !y || !(s = op(s, x, y))) return nullptr;
    }
    return purge(s);
}


static algebraic_p sum1(algebraic_r s, algebraic_r x)
// ----------------------------------------------------------------------------
//   Simply add values
// ----------------------------------------------------------------------------
{
    return s + x;
}


static algebraic_p smallest(algebraic_r s, algebraic_r x)
// ----------------------------------------------------------------------------
//   Simply add values
// ----------------------------------------------------------------------------
{
    int test = 0;
    comparison::compare(&test, s, x);
    return test < 0 ? s : x;
}


static algebraic_p largest(algebraic_r s, algebraic_r x)
// ----------------------------------------------------------------------------
//   Simply add values
// ----------------------------------------------------------------------------
{
    int test = 0;
    comparison::compare(&test, s, x);
    return test > 0 ? s : x;
}


static algebraic_p sum2(algebraic_r s, algebraic_r x)
// ----------------------------------------------------------------------------
//   Add squares
// ----------------------------------------------------------------------------
{
    return s + x * x;
}


static algebraic_p sumxy(algebraic_r s, algebraic_r x, algebraic_r y)
// ----------------------------------------------------------------------------
//   Add squares
// ----------------------------------------------------------------------------
{
    return s + x * y;
}


algebraic_p StatsAccess::sum_x() const
// ----------------------------------------------------------------------------
//   Return the sum of values in the X column
// ----------------------------------------------------------------------------
{
    return sum(sum1, true);
}


algebraic_p StatsAccess::sum_y() const
// ----------------------------------------------------------------------------
//   Return the sum of values in the Y column
// ----------------------------------------------------------------------------
{
    return sum(sum1, false);
}


algebraic_p StatsAccess::sum_xy() const
// ----------------------------------------------------------------------------
//   Return the sum of product of values in X and Y column
// ----------------------------------------------------------------------------
{
    return sum(sumxy);
}


algebraic_p StatsAccess::sum_x2() const
// ----------------------------------------------------------------------------
//   Return the sum of squares of values in the X column
// ----------------------------------------------------------------------------
{
    return sum(sum2, true);
}


algebraic_p StatsAccess::sum_y2() const
// ----------------------------------------------------------------------------
//   Return the sum of squares of values in the Y column
// ----------------------------------------------------------------------------
{
    return sum(sum2, false);
}


algebraic_p StatsAccess::total(sum_fn op) const
// ----------------------------------------------------------------------------
//    Perform an iterative operation on all items
// ----------------------------------------------------------------------------
{
    algebraic_g result;
    algebraic_g row, x, y;
    array_g arow;
    for (object_p robj : *data)
    {
        object::id rty = robj->type();
        bool is_array = rty == object::ID_array;
        bool is_value = object::is_real(rty) || object::is_complex(rty);
        if (!is_value && !is_array)
        {
            rt.type_error();
            return nullptr;
        }

        if (is_array && columns == 1)
        {
            robj = array_p(robj)->objects();
            if (!robj)
                return nullptr;
            is_array = false;
        }
        row = algebraic_p(robj);
        if (result)
        {
            if (is_array)
            {
                array_g ra = array_p(robj);
                arow = array_p(array::make(object::ID_array, nullptr, 0));
                if (!arow)
                    return nullptr;
                if (array_p ares = result->as<array>())
                {
                    array::iterator ai = ares->begin();
                    for (object_p cobj : *ra)
                    {
                        object_p aobj = *ai++;
                        if (!aobj)
                            return nullptr;
                        x = aobj->as_algebraic();
                        y = cobj->as_algebraic();
                        if (!x || !y)
                            return nullptr;
                        x = op(x, y);
                        arow = arow->append(x);
                    }
                    row = +arow;
                }
                else
                {
                    rt.invalid_stats_data_error();
                    return nullptr;
                }
            }
            else
            {
                row = op(result, row);
            }
        }
        result = row;
    }
    return result;
}


algebraic_p StatsAccess::total(sxy_fn op, algebraic_r arg) const
// ----------------------------------------------------------------------------
//    Perform an iterative operation on all items
// ----------------------------------------------------------------------------
{
    algebraic_g result;
    algebraic_g row, x, y, a;
    array_g     arow;
    bool        arg_is_array = arg->type() == object::ID_array;
    for (object_p robj : *data)
    {
        object::id rty = robj->type();
        bool is_array = rty == object::ID_array;
        bool is_value = object::is_real(rty) || object::is_complex(rty);
        if (!is_value && !is_array)
        {
            rt.invalid_stats_data_error();
            return nullptr;
        }

        if (is_array && columns == 1)
        {
            robj = array_p(robj)->objects();
            if (!robj)
                return nullptr;
            is_array = false;
        }
        row = algebraic_p(robj);
        if (is_array)
        {
            array_g ra = array_p(robj);
            arow = array_p(array::make(object::ID_array, nullptr, 0));
            if (!arow)
                return nullptr;
            array::iterator argi =
                arg_is_array ? array_p(+arg)->begin() : ra->begin();
            array_p ares = result ? result->as<array>() : nullptr;
            array::iterator ai = ares ? ares->begin() : ra->begin();
            for (object_p cobj : *ra)
            {
                object_p aobj = ares ? *ai++ : integer::make(0);
                if (!aobj)
                    return nullptr;
                x = aobj->as_algebraic();
                y = cobj->as_algebraic();
                if (!x || !y)
                    return nullptr;
                a = arg_is_array ? algebraic_p(*argi++) : +arg;
                x = op(x, y, a);
                if (!x)
                    return nullptr;
                arow = arow->append(x);
                if (!arow)
                    return nullptr;
            }
            row = +arow;
        }
        else if (result)
        {
            row = op(result, row, arg);
        }
        else
        {
            result = integer::make(0);
            row = op(result, row, arg);
        }
        result = row;
    }
    return result;
}


algebraic_p StatsAccess::total() const
// ----------------------------------------------------------------------------
//  Perform a sum of the columns
// ----------------------------------------------------------------------------
{
    return total(sum1);
}


algebraic_p StatsAccess::min() const
// ----------------------------------------------------------------------------
//  Find the minimum of all columns
// ----------------------------------------------------------------------------
{
    return total(smallest);
}


algebraic_p StatsAccess::max() const
// ----------------------------------------------------------------------------
//  Find the maximum of all columns
// ----------------------------------------------------------------------------
{
    return total(largest);
}


algebraic_p StatsAccess::average() const
// ----------------------------------------------------------------------------
//   Compute the average value
// ----------------------------------------------------------------------------
{
    if (rows <= 0)
    {
        rt.insufficient_stats_data_error();
        return nullptr;
    }
    if (algebraic_g sum = total())
    {
        algebraic_g count = integer::make(rows);
        sum = sum / count;
        return sum;
    }
    return nullptr;
}


static algebraic_p list_median(list_g &data)
// ----------------------------------------------------------------------------
//   Find the median in a one-dimensional sorted list or array
// ----------------------------------------------------------------------------
{
    // List needs to be sorted
    data = data->sort();
    if (!data)
        return nullptr;

    size_t count = data->items();
    if (count & 1)
        return data->at(count/2)->as_algebraic();

    size_t      half = count / 2;
    algebraic_g two  = integer::make(2);
    algebraic_g l   = data->at(half - 1)->as_algebraic();
    algebraic_g h   = data->at(half - 0)->as_algebraic();
    return (l + h) / two;
}


algebraic_p StatsAccess::median() const
// ----------------------------------------------------------------------------
//   Compute the median
// ----------------------------------------------------------------------------
{
    if (rows <= 0)
    {
        rt.insufficient_stats_data_error();
        return nullptr;
    }

    scribble    scr;
    algebraic_g m;
    for (size_t c = 0; c < columns; c++)
    {
        object_p col = data->column(c);
        if (list_g lcol = col->as_array_or_list())
        {
            m = list_median(lcol);
            if (columns == 1)
                return m;
            if (!m || !scr.append(+m))
                return nullptr;
        }
        else if (c == 0 && columns == 1)
        {
            list_g d = +data;
            return list_median(d);
        }
        else
        {
            rt.invalid_stats_data_error();
            return nullptr;
        }
    }
    return list::make(data->type(), scr.scratch(), scr.growth());
}


static algebraic_p do_variance(algebraic_r s, algebraic_r x, algebraic_r mean)
// ----------------------------------------------------------------------------
//   Compute the terms of the variance
// ----------------------------------------------------------------------------
{
    algebraic_g xdev = (x - mean);
    return s + xdev * xdev;
}


algebraic_p StatsAccess::variance(bool population) const
// ----------------------------------------------------------------------------
//   Use one centered sum with the appropriate sample/population divisor.
// ----------------------------------------------------------------------------
{
    if (rows <= size_t(!population))
    {
        rt.insufficient_stats_data_error();
        return nullptr;
    }
    if (algebraic_g mean = average())
    {
        algebraic_g sum = total(do_variance, mean);
        if (!sum) return nullptr;
        return sum / integer::make(rows - !population);
    }
    return nullptr;
}


algebraic_p StatsAccess::standard_deviation(bool population) const
// ----------------------------------------------------------------------------
//   Compute sample or population standard deviation.
// ----------------------------------------------------------------------------
{
    if (algebraic_g var = variance(population))
    {
        if (array_p vara = var->as<array>())
            return vara->map(sqrt::evaluate);
        return sqrt::evaluate(var);
    }
    return nullptr;
}


bool StatsAccess::moments(algebraic_g &avg_x, algebraic_g &avg_y,
                          algebraic_g &cross, algebraic_g &xx, algebraic_g &yy,
                          bool norms) const
// ----------------------------------------------------------------------------
//   Centered moments in the selected fit coordinates, shared by LR and r.
// ----------------------------------------------------------------------------
{
    if (!rows)
    {
        rt.insufficient_stats_data_error();
        return false;
    }
    algebraic_g n = integer::make(rows);
    avg_x = sum_x(); avg_y = sum_y();
    if (!avg_x || !avg_y || !(avg_x = avg_x / n) || !(avg_y = avg_y / n))
        return false;
    cross = xx = yy = integer::make(0);
    algebraic_g x, y;
    for (object_g row : *data)
    {
        if (!pair(row, x, y)) return false;
        x = fit_transform(x, true);
        y = fit_transform(y, false);
        if (!x || !y || !(x = x - avg_x) || !(y = y - avg_y) ||
            !(cross = cross + x * y)) return false;
        if (norms && (!(xx = xx + x * x) || !(yy = yy + y * y))) return false;
    }
    return !rt.error();
}


algebraic_p StatsAccess::covariance(bool population, bool corr) const
{
    if (rows <= size_t(corr || !population))
    {
        rt.insufficient_stats_data_error();
        return nullptr;
    }
    algebraic_g mx, my, cross, xx, yy;
    if (!moments(mx, my, cross, xx, yy, corr)) return nullptr;
    if (!corr) return cross / integer::make(rows - !population);
    if (xx->is_zero(false) || yy->is_zero(false))
    {
        rt.domain_error();
        return nullptr;
    }
    return cross / sqrt::evaluate(xx * yy);
}


algebraic_p StatsAccess::correlation() const
{
    return covariance(true, true);
}


algebraic_p StatsAccess::r_squared() const
{
    if (algebraic_g r = correlation())
    {
        if (r->is_real()) return r * r;
        rt.domain_error();
    }
    return nullptr;
}


bool StatsAccess::pair(object_p row, algebraic_g &x, algebraic_g &y) const
// ----------------------------------------------------------------------------
//   Read the selected columns without changing stack or statistics settings.
// ----------------------------------------------------------------------------
{
    if (array_p a = row->as<array>())
    {
        object_p xo = a->at(xcol - 1), yo = a->at(ycol - 1);
        if (xo && yo)
        {
            x = xo->as_algebraic();
            y = yo->as_algebraic();
            if (x && y) return true;
        }
    }
    else if (xcol == 1 && ycol == 1 && (row->is_real() || row->is_complex()))
    {
        x = y = algebraic_p(row);
        return true;
    }
    rt.invalid_stats_data_error();
    return false;
}


bool StatsAccess::bounds(algebraic_g &xmin, algebraic_g &xmax,
                         algebraic_g &ymin, algebraic_g &ymax) const
// ----------------------------------------------------------------------------
//   Real selected-column bounds shared by BestFit and statistical plotting.
// ----------------------------------------------------------------------------
{
    if (!two_columns() || !rows)
    {
        if (!rt.error()) rt.insufficient_stats_data_error();
        return false;
    }
    algebraic_g x, y;
    for (object_g row : *data)
    {
        if (!pair(row, x, y)) return false;
        if (!x->is_real() || !y->is_real())
        {
            rt.invalid_stats_data_error();
            return false;
        }
        if (!xmin || algebraic::compare(x, xmin) < 0) xmin = x;
        if (!xmax || algebraic::compare(x, xmax) > 0) xmax = x;
        if (!ymin || algebraic::compare(y, ymin) < 0) ymin = y;
        if (!ymax || algebraic::compare(y, ymax) > 0) ymax = y;
        if (rt.error()) return false;
    }
    return xmin && xmax && ymin && ymax;
}


algebraic_p StatsAccess::covariance() const
// ----------------------------------------------------------------------------
//   Covariance
// ----------------------------------------------------------------------------
{
    return covariance(false);
}


algebraic_p StatsAccess::population_covariance() const
// ----------------------------------------------------------------------------
//   Compute the population covariance
// ----------------------------------------------------------------------------
{
    return covariance(true);
}


algebraic_p StatsAccess::regression_formula(bool numeric) const
// ----------------------------------------------------------------------------
//   Return the regression formula
// ----------------------------------------------------------------------------
{
    algebraic_g x = +symbol::make("x");
    algebraic_g a = slope;
    algebraic_g b = intercept;
    // Convert only the returned expression's coefficients, never saved values.
    if (numeric && (!algebraic::to_decimal(a, true) || !algebraic::to_decimal(b, true)))
        return nullptr;
    switch(model)
    {
    default:
    case object::ID_LinearFit:          x = a * x + b; break;
    case object::ID_LogarithmicFit:     x = a * ln::run(x) + b; break;
    case object::ID_ExponentialFit:     x = b * exp::run(a * x); break;
    case object::ID_PowerFit:           x = b * pow(x, a); break;
    }
    return x;
}


algebraic_p StatsAccess::regression_formula_inverse() const
// ----------------------------------------------------------------------------
//   Return the inverse regression formula
// ----------------------------------------------------------------------------
{
    algebraic_g x = +symbol::make("x");
    algebraic_g a = slope;
    algebraic_g b = intercept;
    switch(model)
    {
    default:
    case object::ID_LinearFit:          x = (x - b) / a; break;
    case object::ID_LogarithmicFit:     x = exp::run((x - b) / a); break;
    case object::ID_ExponentialFit:     x = ln::run(x / b) / a; break;
    case object::ID_PowerFit:           x = pow(x / b, inv::run(a)); break;
    }
    return x;
}


algebraic_p StatsAccess::predict_x() const
// ----------------------------------------------------------------------------
//   Compute predicted X value
// ----------------------------------------------------------------------------
{
    return predict(true);
}

algebraic_p StatsAccess::predict_y() const
// ----------------------------------------------------------------------------
//   Compute predicted X value
// ----------------------------------------------------------------------------
{
    return predict(false);
}


algebraic_p StatsAccess::predict(bool predx) const
// ----------------------------------------------------------------------------
//   Compute predicted X value
// ----------------------------------------------------------------------------
{
    if (object_g obj = rt.top())
    {
        if (obj->is_algebraic())
        {
            if (algebraic_g formula = predx
                ? regression_formula_inverse()
                : regression_formula())
            {
                if (expression_g expr = formula->as<expression>())
                {
                    symbol_g         name = symbol::make("x");
                    save<symbol_g *> iref(expression::independent, &name);
                    save<object_g *> ival(expression::independent_value, &obj);
                    return expr->evaluate();
                }
                return formula;
            }
        }
        else
        {
            rt.type_error();
        }
    }
    return nullptr;
}


bool StatsAccess::linear_regression()
// ----------------------------------------------------------------------------
//   Compute coefficients in the selected model; commit only on success.
// ----------------------------------------------------------------------------
{
    if (!*this || !two_columns())
        return false;
    if (rows < 2)
    {
        rt.insufficient_stats_data_error();
        return false;
    }
    algebraic_g mx, my, cross, xx, yy;
    if (!moments(mx, my, cross, xx, yy, true)) return false;
    if (xx->is_zero(false))
    {
        rt.domain_error();
        return false;
    }
    algebraic_g a = cross / xx;
    if (!a) return false;
    algebraic_g b = my - a * mx;
    if (b && (model == object::ID_ExponentialFit || model == object::ID_PowerFit))
        b = exp::evaluate(b);
    if (!b || rt.error()) return false;
    slope = a;
    intercept = b;
    return true;
}


object::result StatsAccess::evaluate(eval_fn op, bool two_columns, bool fresh)
// ----------------------------------------------------------------------------
//   Evaluate a a given statistical function for RPL
// ----------------------------------------------------------------------------
{
    StatsAccess stats;
    if (!stats || rt.error() || (two_columns && !stats.two_columns()))
        return object::ERROR;

    bool pred = op == &StatsAccess::predict_x || op == &StatsAccess::predict_y;
    if ((pred && !rt.args(1)) || (fresh && !stats.linear_regression()))
        return object::ERROR;
    object::id fit = stats.model;
    if (Settings.LinearFitSums() &&
        (op == &StatsAccess::sum_x || op == &StatsAccess::sum_y ||
         op == &StatsAccess::sum_xy || op == &StatsAccess::sum_x2 ||
         op == &StatsAccess::sum_y2))
        stats.model = object::ID_LinearFit;
    algebraic_g value = (stats.*op)();
    stats.model = fit;
    if (!value || rt.error()) return object::ERROR;
    return (pred ? rt.top(+value) : rt.push(+value)) ? object::OK : object::ERROR;
}


bool StatsAccess::frequency_bins(algebraic_r xmin,
                                 algebraic_r xwidth,
                                 algebraic_r nbins,
                                 array_g    &bins,
                                 array_g    &outliers)
// ----------------------------------------------------------------------------
//   Compute frequency bins from statistical data
// ----------------------------------------------------------------------------
{
    return frequency_bins(data, xcol, xmin, xwidth, nbins, bins, outliers);
}


bool StatsAccess::frequency_bins(array_r     data,
                                 size_t      xcol,
                                 algebraic_r xmin,
                                 algebraic_r xwidth,
                                 algebraic_r nbins,
                                 array_g    &bins,
                                 array_g    &outliers)
// ----------------------------------------------------------------------------
//   Compute frequency bins from statistical data
// ----------------------------------------------------------------------------
{
    // We need some input data
    if (!data)
    {
        rt.invalid_stats_data_error();
        return false;
    }

    // Check that the width is a strictly positive real
    if (!xwidth -> is_real())
    {
        rt.type_error();
        return false;
    }
    if (xwidth->is_zero(true) || xwidth->is_negative(true))
    {
        rt.value_error();
        return false;
    }

    // Save stack depth before pushing temporary bin counters
    stack_depth_restore sdr;

    // Create array to store bin counts (nbins + 2 for underflow/overflow)
    uint count = nbins->as_uint32(0, true);
    integer_g zero = integer::make(0);
    if (!zero || rt.error())
        return false;
    for (uint i = 0; i < count + 2; i++)
        if (!rt.push(+zero))
            return false;

    // Create integer 1 for incrementing bins (reuse in loop)
    algebraic_g one = integer::make(1);
    algebraic_g nb = integer::make(count);
    if (!one || !nb)
        return false;

    // Process each data point in the independent column
    for (object_p robj : *data)
    {
        algebraic_g value;

        // Handle different data formats
        if (robj->is_real() || robj->is_complex())
        {
            // Single value - use it directly if xcol is 1
            if (xcol == 1)
                value = algebraic_p(robj);
        }
        else if (robj->type() == object::ID_array)
        {
            // Row array - extract the xcol-th element
            array_p row = array_p(robj);
            uint col = 1;
            for (object_p cobj : *row)
            {
                if (col == xcol)
                {
                    if (cobj->is_real() || cobj->is_complex())
                        value = algebraic_p(cobj);
                    break;
                }
                col++;
            }
        }

        if (!value)
            continue;

        // Determine which bin this value falls into
        algebraic_g bin = (value - xmin) / xwidth;
        if (!bin)
            return false;
        int ibin = bin->is_negative(true) ? -1 : bin->as_int32(0, true);
        if (rt.error())
            return false;

        // Check if we are in outliers
        if (ibin >= int(count))
            ibin = count + 1;
        else if (ibin < 0)
            ibin = count;
        else
            ibin = count + ~ibin;

        // Increment the corresponding bin
        bin = rt.stack(ibin)->as_algebraic();
        if (!bin)
        {
            ASSERT(bin && "Bin value became non-algebraic");
            rt.internal_error();
            return false;
        }
        bin = bin + one;
        if (!bin)
            return false;
        rt.stack(ibin, +bin);
    }

    // Build result array for normal bins
    bins = array::from_stack(count, 1, false);
    outliers = array::from_stack(2, 0, false);

    return bins && outliers;
}



// ============================================================================
//
//   User-level data analysis commands
//
// ============================================================================

COMMAND_BODY(DataSize)
// ----------------------------------------------------------------------------
//   Return the number of entries in statistics data
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::num_rows, false);
}


COMMAND_BODY(DataTotal)
// ----------------------------------------------------------------------------
//   Compute the sum of items
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::total, false);
}


COMMAND_BODY(Average)
// ----------------------------------------------------------------------------
//   Compute the mean of all input data
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::average, false);
}


COMMAND_BODY(Median)
// ----------------------------------------------------------------------------
//  Find the median of the input data
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::median, false);
}



COMMAND_BODY(MinData)
// ----------------------------------------------------------------------------
//  Find the minimum of all data
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::min, false);
}



COMMAND_BODY(MaxData)
// ----------------------------------------------------------------------------
//  Find the maximum of all data
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::max, false);
}


COMMAND_BODY(SumOfX)
// ----------------------------------------------------------------------------
//  Compute the sum of X values
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::sum_x, true);
}



COMMAND_BODY(SumOfY)
// ----------------------------------------------------------------------------
//  Compute the sum of Y values
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::sum_y, true);
}



COMMAND_BODY(SumOfXY)
// ----------------------------------------------------------------------------
//  Compute the sum of X*Y products
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::sum_xy, true);
}



COMMAND_BODY(SumOfXSquares)
// ----------------------------------------------------------------------------
//  Compute the sum of X squared
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::sum_x2, true);
}



COMMAND_BODY(SumOfYSquares)
// ----------------------------------------------------------------------------
//  Compute the sum of Y squared
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::sum_y2, true);
}


COMMAND_BODY(Variance)
// ----------------------------------------------------------------------------
//   Compute the variance
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::variance, false);
}


COMMAND_BODY(StandardDeviation)
// ----------------------------------------------------------------------------
//   Compute the standard deviation (square root of variance)
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::standard_deviation, false);
}


COMMAND_BODY(Correlation)
// ----------------------------------------------------------------------------
//  Compute the correlation
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::correlation, true);
}



COMMAND_BODY(Covariance)
// ----------------------------------------------------------------------------
//   Compute the covariance
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::covariance, true);
}


COMMAND_BODY(PopulationVariance)
// ----------------------------------------------------------------------------
//  Compute the population variance
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::population_variance, false);
}



COMMAND_BODY(PopulationStandardDeviation)
// ----------------------------------------------------------------------------
//  Compute population standard deviation
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::population_standard_deviation, false);
}



COMMAND_BODY(PopulationCovariance)
// ----------------------------------------------------------------------------
//  Compute population covariance
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::population_covariance, true);
}



COMMAND_BODY(FrequencyBins)
// ----------------------------------------------------------------------------
//  Compute frequency bins for the independent column in the data
// ----------------------------------------------------------------------------
//  Stack: xmin xwidth nbins -> [[n1 ... nn]] [nlow nhigh]
{
    algebraic_g xmin   = algebraic_p(rt.stack(2));
    algebraic_g xwidth = algebraic_p(rt.stack(1));
    algebraic_g nbins  = algebraic_p(rt.stack(0));
    if (!xmin || !xwidth || !nbins)
        return ERROR;

    StatsAccess stats;
    array_g bins, outliers;
    if (stats.frequency_bins(xmin, xwidth,nbins, bins, outliers)        &&
        rt.drop()                                                       &&
        rt.stack(1, +bins)                                              &&
        rt.stack(0, +outliers))
        return OK;
    return ERROR;
}


static object::result set_columns(bool setx, bool sety)
// ----------------------------------------------------------------------------
//   Set a default column from the stack
// ----------------------------------------------------------------------------
{
    StatsParameters::Access stats;
    if (!stats)
        return object::ERROR;
    size_t xc = stats.xcol, yc = stats.ycol;
    if (setx) xc = rt.stack(sety)->as_uint32(1, true);
    if (sety) yc = rt.top()->as_uint32(2, true);
    if (!xc || !yc || rt.error())
    {
        if (!rt.error()) rt.invalid_stats_parameters_error();
        return object::ERROR;
    }
    stats.xcol = xc; stats.ycol = yc;
    rt.drop(setx + sety);
    return object::OK;
}


COMMAND_BODY(IndependentColumn)
// ----------------------------------------------------------------------------
//   Set the independent (X) column
// ----------------------------------------------------------------------------
{
    return set_columns(true, false);
}



COMMAND_BODY(DependentColumn)
// ----------------------------------------------------------------------------
//  Set the depeendent (Y) column
// ----------------------------------------------------------------------------
{
    return set_columns(false, true);
}



COMMAND_BODY(DataColumns)
// ----------------------------------------------------------------------------
//  Set both X and Y
// ----------------------------------------------------------------------------
{
    return set_columns(true, true);
}



COMMAND_BODY(Intercept)
// ----------------------------------------------------------------------------
//   Return current intercept value
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::intercept_value, true);
}



COMMAND_BODY(Slope)
// ----------------------------------------------------------------------------
//   Return the current slope
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::slope_value, true);
}



bool StatsAccess::push_formula() const
{
    algebraic_g formula = regression_formula_decimal();
    return formula && !rt.error() && rt.push(+formula);
}


object::result StatsAccess::fit(object::id type, bool equation)
// ----------------------------------------------------------------------------
//   Fit a model; STAT returns one formula, RPL LR returns coefficients.
// ----------------------------------------------------------------------------
{
    StatsAccess stats;
    object::id prior = stats.model;
    algebraic_g old_a = stats.slope, old_b = stats.intercept;
    if (type != object::ID_LinearRegression)
        stats.model = type;
    if (stats.linear_regression())
    {
        if (equation)
        {
            if (stats.push_formula()) return object::OK;
        }
        else
        {
            tag_g itag = tag::make("Intercept", +stats.intercept);
            tag_g stag = tag::make("Slope", +stats.slope);
            if (itag && stag && rt.push(+itag))
            {
                if (rt.push(+stag)) return object::OK;
                rt.drop();
            }
        }
    }
    stats.model = prior;
    stats.slope = old_a;
    stats.intercept = old_b;
    return object::ERROR;
}


COMMAND_BODY(LinearRegression)
{
    return StatsAccess::fit(ID_LinearRegression);
}


COMMAND_BODY(RegressionFormula)
// ----------------------------------------------------------------------------
//   Compute the regression formula
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::regression_formula, true);
}


COMMAND_BODY(PredictX)
// ----------------------------------------------------------------------------
//   Predict the X value
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::predict_x, true);
}


COMMAND_BODY(PredictY)
// ----------------------------------------------------------------------------
//   Predict the Y value
// ----------------------------------------------------------------------------
{
    return StatsAccess::evaluate(&StatsAccess::predict_y, true);
}


object::result StatsAccess::best_fit(bool equation)
// ----------------------------------------------------------------------------
//   Rank eligible models by absolute r (equivalently r squared).
// ----------------------------------------------------------------------------
{
    StatsAccess stats;
    algebraic_g xmin, xmax, ymin, ymax;
    if (!stats || !stats.bounds(xmin, xmax, ymin, ymax))
        return object::ERROR;
    if (stats.rows < 2 || algebraic::compare(xmin, xmax) == 0 ||
        algebraic::compare(ymin, ymax) == 0)
    {
        rt.domain_error();
        return object::ERROR;
    }
    bool xpos = !xmin->is_negative(false) && !xmin->is_zero(false);
    bool ypos = !ymin->is_negative(false) && !ymin->is_zero(false);
    object::id prior = stats.model, best_model = prior;
    algebraic_g old_a = stats.slope, old_b = stats.intercept;
    algebraic_g best;
    bool complete = true;
    for (uint type = object::ID_LinearFit; type <= object::ID_LogarithmicFit; type++)
    {
        if ((type == object::ID_LogarithmicFit || type == object::ID_PowerFit) && !xpos)
            continue;
        if ((type == object::ID_ExponentialFit || type == object::ID_PowerFit) && !ypos)
            continue;
        stats.model = object::id(type);
        algebraic_g score = stats.r_squared();
        if (!score || rt.error()) { complete = false; break; }
        if (!best || algebraic::compare(score, best) > 0)
        {
            best = score;
            best_model = stats.model;
        }
        if (rt.error() || program::interrupted()) { complete = false; break; }
    }
    if (complete && !rt.error() && !program::halted && best)
    {
        stats.model = best_model;
        if (stats.linear_regression() && (!equation || stats.push_formula())) return object::OK;
    }
    stats.model = prior;
    stats.slope = old_a;
    stats.intercept = old_b;
    if (!rt.error()) rt.domain_error();
    return object::ERROR;
}


COMMAND_BODY(BestFit)
{
    return StatsAccess::best_fit();
}


COMMAND_BODY(RSquared)
{
    return StatsAccess::evaluate(&StatsAccess::r_squared, true);
}


static object::result set_fit(object::id type)
// ----------------------------------------------------------------------------
//   Set the fit model in statistics parameters
// ----------------------------------------------------------------------------
{
    StatsParameters::Access stats;
    stats.model = type;
    return object::OK;
}


COMMAND_BODY(LinearFit)
// ----------------------------------------------------------------------------
//   Select linear fit
// ----------------------------------------------------------------------------
{
    return set_fit(ID_LinearFit);
}


COMMAND_BODY(ExponentialFit)
// ----------------------------------------------------------------------------
//   Select exponential fit
// ----------------------------------------------------------------------------
{
    return set_fit(ID_ExponentialFit);
}


COMMAND_BODY(PowerFit)
// ----------------------------------------------------------------------------
//   Select power fit
// ----------------------------------------------------------------------------
{
    return set_fit(ID_PowerFit);
}


COMMAND_BODY(LogarithmicFit)
// ----------------------------------------------------------------------------
//   Select logarithmic fit
// ----------------------------------------------------------------------------
{
    return set_fit(ID_LogarithmicFit);
}



// ============================================================================
//
//   Random number generation
//
// ============================================================================
//   The algorithm uses an additive congruential random number generator,
//   aka ACORN, see http://acorn.wikramaratna.org/concept.html.
//   The reason for this choice is that it's simple, fast, passes all the
//   TESTU01 tests, can be easily adapated for variable precision,
//   and uses relatively little memory (the memory being RPL-manageeable)

RECORDER(acorn, 16, "Additive congruential random number generator (ACORN)");

static bignum_g        *acorn       = nullptr;
static size_t           acorn_order = 0;


static void random_seed(ularge seed)
// ----------------------------------------------------------------------------
//   Initialize the random number generator with the given seed
// ----------------------------------------------------------------------------
{
    record(acorn, "Setting seed %lu", seed);

    // The ACORN must be a relative prime to the modulus, which is a power of 2
    // So if it's even, we make it odd.
    if (~seed & 1)
        seed = ~seed;

    for (size_t i = 0; i < acorn_order; i++)
    {
        acorn[i] = rt.make<based_bignum>(seed);
        record(acorn, "  [%u] = %lu", i, seed);
        seed *= 0x1081 + (i << 13);
    }
}


static void random_init()
// ----------------------------------------------------------------------------
//   Initialization of the random number generator data
// ----------------------------------------------------------------------------
{
    if (!acorn || acorn_order != Settings.RandomGeneratorOrder())
    {
        record(acorn, "Initializing from %p order %u to %u",
               acorn, acorn_order, Settings.RandomGeneratorOrder());

        ularge seed;
        if (acorn)
        {
            seed = acorn[0]->value<ularge>();
            record(acorn, "Freeing %p size %u, seed %lu",
                   acorn, acorn_order, seed);

            // No operator new[] nor operator delete[] in embedded runtime
            for (size_t i = acorn_order; i --> 0; )
                (acorn + i)->~bignum_g();
            free(acorn);
            acorn = nullptr;
        }
        else
        {
            seed = 3 * sys_current_ms();
            record(acorn, "Initialize with random seed %lu", seed);
        }
        acorn_order = Settings.RandomGeneratorOrder();

        // No operator new[] nor operator delete[] in embedded runtime
        acorn = (bignum_g *) calloc(acorn_order, sizeof(bignum_g));
        record(acorn, "Allocated %p size %u", acorn, acorn_order);
        if (!acorn)
        {
            acorn_order = 0;
            rt.out_of_memory_error();
        }
        else
        {
            // Initialize the smart pointers
            for (size_t i = 0; i < acorn_order; i++)
                new(acorn + i) bignum_g;

            // Populate the original seed
            random_seed(seed);
        }
    }
}


algebraic_p random_number()
// ----------------------------------------------------------------------------
//   Compute a random number between 0 and 1 using ACORN algorithm
// ----------------------------------------------------------------------------
//   This is computed using the current wordsize
{
    random_init();

    // Compute the next iteration for ACORN
    settings::SaveWordSize sws(Settings.RandomGeneratorBits());
    bignum_p last = nullptr;
    for (size_t k = 1; k < acorn_order; k++)
        last = acorn[k] = acorn[k] + acorn[k-1];

    // Now generate a decimal between 0 and 1 with it
    decimal_p result = decimal::from_random_seed(last);
    record(acorn, "Random number %t decimal %t", last, result);
    return result;
}


algebraic_p random_number(algebraic_r min, algebraic_r max)
// ----------------------------------------------------------------------------
//   Compute a random number between the two given numbers
// ----------------------------------------------------------------------------
{
    if (algebraic_g val = random_number())
    {
        if (min->is_integer() && max->is_integer())
        {
            algebraic_g one = decimal::make(1, 0);
            algebraic_g half = decimal::make(5, -1);
            val = floor::run(val * (max - min + one) + min);
            algebraic::to_integer(val);
        }
        else
        {
            val = val * (max - min) + min;
        }
        return val;
    }
    return nullptr;
}


COMMAND_BODY(Random)
// ----------------------------------------------------------------------------
//   Generate a random number between the two input values
// ----------------------------------------------------------------------------
{
    if (algebraic_g max = rt.stack(0)->as_algebraic())
    {
        if (algebraic_g min = rt.stack(1)->as_algebraic())
        {
            if (algebraic_g val = random_number(min, max))
            {
                if (rt.drop() && rt.top(+val))
                    return OK;
            }
        }
        if (!rt.error())
            rt.type_error();
    }
    return ERROR;
}


COMMAND_BODY(RandomNumber)
// ----------------------------------------------------------------------------
//   Generate a random number between 0 and 1 (1 is excluded)
// ----------------------------------------------------------------------------
{
    if (algebraic_g val = random_number())
        if (rt.push(+val))
            return OK;
    return ERROR;
}


COMMAND_BODY(RandomSeed)
// ----------------------------------------------------------------------------
//   Select the random seed for random number generation
// ----------------------------------------------------------------------------
{
    if (object_p seedobj = rt.top())
    {
        if (algebraic_g seednum = seedobj->as_real())
        {
            rt.drop();
            random_init();
            if (seednum->is_zero(false))
            {
                random_seed(sys_current_ms());
                return OK;
            }
            ularge seed = 0;
            size_t sz = seednum->size();
            byte_p p = byte_p(+seednum);
            for (size_t i = 0; i < sz; i++)
                seed = (seed * 0x1081) ^ p[i];
            random_seed(seed);
            return OK;
        }
        rt.type_error();
    }
    return ERROR;
}
