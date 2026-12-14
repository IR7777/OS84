// ****************************************************************************
//  constants.cc                                                  DB48X project
// ****************************************************************************
//
//   File Description:
//
//     Constant values loaded from a constants file
//
//
//
//
//
//
//
//
// ****************************************************************************
//   (C) 2024 Christophe de Dinechin <christophe@dinechin.org>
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

#include "constants.h"

#include "algebraic.h"
#include "arithmetic.h"
#include "compare.h"
#include "equations.h"
#include "expression.h"
#include "file.h"
#include "files.h"
#include "functions.h"
#include "grob.h"
#include "library.h"
#include "parser.h"
#include "renderer.h"
#include "settings.h"
#include "unit.h"
#include "user_interface.h"
#include "utf8.h"
#include "variables.h"

RECORDER(constants,         16, "Constant objects");
RECORDER(constants_error,   16, "Error on constant objects");


// ============================================================================
//
//   Parsing the constant from the constant file
//
// ============================================================================

PARSE_BODY(constant)
// ----------------------------------------------------------------------------
//    Skip, the actual parsing is done in the symbol parser
// ----------------------------------------------------------------------------
{
    return do_parsing(constants, p);
}


SIZE_BODY(constant)
// ----------------------------------------------------------------------------
//   Compute the size
// ----------------------------------------------------------------------------
{
    object_p p = object_p(payload(o));
    p += leb128size(p);
    return byte_p(p) - byte_p(o);
}


RENDER_BODY(constant)
// ----------------------------------------------------------------------------
//   Render the constant into the given constant buffer
// ----------------------------------------------------------------------------
{
    return do_rendering(constants, o, r);
}


GRAPH_BODY(constant)
// ----------------------------------------------------------------------------
//   Do not italicize constants, but render as bold
// ----------------------------------------------------------------------------
{
    using pixsize = grob::pixsize;

    grob_g sym = object::do_graph(o, g);
    if (!sym)
        return nullptr;

    pixsize sw    = sym->width();
    pixsize sh    = sym->height();
    pixsize rw    = sw + 1;
    pixsize rh    = sh;
    grob_g result = g.grob(rw, rh);
    if (!result)
        return nullptr;

    grob::surface ss = sym->pixels();
    grob::surface rs = result->pixels();

    rs.fill(0, 0, rw, rh, g.background);
    rs.copy(ss, 0, 0);
    blitter::blit<blitter::DRAW>(rs, ss,
                                 rect(1, 0, sw, sh-1), point(),
                                 blitter::blitop_and, pattern::black);

    return result;
}


EVAL_BODY(constant)
// ----------------------------------------------------------------------------
//   Check if we need to convert to numeric
// ----------------------------------------------------------------------------
{
    // Check if we should preserve the constant as is
    if (!Settings.NumericalConstants() && !Settings.NumericalResults())
        return rt.push(o) ? OK : ERROR;
    object_p value = o->numerical_value();
    return value && rt.push(value) ? OK : ERROR;
}


HELP_BODY(constant)
// ----------------------------------------------------------------------------
//   Help topic for constants
// ----------------------------------------------------------------------------
{
    return o->do_instance_help(constant::constants);
}


algebraic_p constant::numerical_value() const
// ----------------------------------------------------------------------------
//   Evaluate a constant as a numerical value
// ----------------------------------------------------------------------------
{
    save<bool> nodates(unit::nodates, true);
    if (algebraic_g a = value())
    {
        to_decimal(a, true);
        return a;
    }
    return nullptr;
}


algebraic_p constant::range() const
// ----------------------------------------------------------------------------
//   Evaluate a constant as a range
// ----------------------------------------------------------------------------
{
    save<bool> nodates(unit::nodates, true);
    if (algebraic_g value = specification())
    {
        algebraic_g uncertainty;
        if (array_p spec = value->as<array>())
        {
            if (object_p obj = spec->at(0))
                if (algebraic_p alg = obj->as_extended_algebraic())
                    value = alg;
            if (object_p obj = spec->at(1))
                if (algebraic_p alg = obj->as_extended_algebraic())
                    uncertainty = alg;
        }
        if (!uncertainty)
        {
            rt.invalid_constant_error();
            return nullptr;
        }
        if (value)
            to_decimal(value, true);
        to_decimal(uncertainty, true);

        algebraic_g uexpr;
        if (unit_g uval = unit::get(value))
        {
            uexpr = uval->uexpr();
            if (!uval->convert(uncertainty))
                return nullptr;
            unit_g uunc = unit::get(uncertainty);
            if (!uunc)
                return nullptr;
            value = uval->value();
            uncertainty = uunc->value();
        }
        if (value && uncertainty)
        {
            if (range::adjust_input(ID_drange, value, uncertainty))
                if (range_p range = range::make(ID_drange, value, uncertainty))
                    value = range;
            if (uexpr && value)
                value = unit::make(value, uexpr);
        }
        return value;
    }
    return nullptr;
}


MENU_BODY(constant_menu)
// ----------------------------------------------------------------------------
//   Build a constants menu
// ----------------------------------------------------------------------------
{
    return o->do_submenu(constant::constants, mi);
}


HELP_BODY(constant_menu)
// ----------------------------------------------------------------------------
//   Show the help for the given constant
// ----------------------------------------------------------------------------
{
    return o->do_menu_help(constant::constants, o);
}


EVAL_BODY(constant_menu_name)
// ----------------------------------------------------------------------------
//   Put the name of a constant on the stack
// ----------------------------------------------------------------------------
{
    rt.command(static_object(ID_ConstantName));
    int key = ui.evaluating;
    unicode pfx = ui.character_left_of_cursor();
    const constant::config &cfg = pfx == U'Ⓡ' ? relative_uncertainty::relative
                                : pfx == U'Ⓢ' ? standard_uncertainty::standard
                                              : constant::constants;
    if (object_p cstobj = constant::do_key(cfg, key))
        if (constant_p cst = cstobj->as<constant>())
            if (rt.push(cst))
                return OK;
    if (!rt.error())
        rt.type_error();
    return ERROR;
}


INSERT_BODY(constant_menu_name)
// ----------------------------------------------------------------------------
//   Put the name of a constant in the editor
// ----------------------------------------------------------------------------
{
    int key = ui.evaluating;
    unicode prefix = ui.character_left_of_cursor();
    bool noprefix = prefix == U'Ⓒ' || prefix == U'Ⓡ' || prefix == U'Ⓢ';
    return ui.insert_softkey(key, noprefix ? "" : " Ⓒ", " ", false);
}


HELP_BODY(constant_menu_name)
// ----------------------------------------------------------------------------
//   Put the help for a given constant name
// ----------------------------------------------------------------------------
{
    int key = ui.evaluating;
    if (object_p cstobj = constant::do_key(constant::constants, key))
        if (constant_p cst = cstobj->as<constant>())
            return cst->help();
    return utf8("Constants");
}


EVAL_BODY(constant_menu_value)
// ----------------------------------------------------------------------------
//   Put the value of a constant on the stack
// ----------------------------------------------------------------------------
{
    rt.command(static_object(ID_ConstantValue));
    int key = ui.evaluating;
    if (object_p cstobj = constant::do_key(constant::constants, key))
        if (constant_p cst = cstobj->as<constant>())
            if (algebraic_p value = cst->numerical_value())
                if (rt.push(value))
                    return OK;
    if (!rt.error())
        rt.type_error();
    return ERROR;
}


INSERT_BODY(constant_menu_value)
// ----------------------------------------------------------------------------
//   Insert the value of a constant
// ----------------------------------------------------------------------------
{
    int key = ui.evaluating;
    if (object_p cstobj = constant::do_key(constant::constants, key))
        if (constant_p cst = cstobj->as<constant>())
            if (object_p value = cst->numerical_value())
                return ui.insert_object(value, " ", " ");
    return ERROR;
}


HELP_BODY(constant_menu_value)
// ----------------------------------------------------------------------------
//   Put the help for a given constant name
// ----------------------------------------------------------------------------
{
    return constant_menu_name::do_help(nullptr);
}


EVAL_BODY(constant_menu_range)
// ----------------------------------------------------------------------------
//   Put the value of a constant on the stack
// ----------------------------------------------------------------------------
{
    rt.command(static_object(ID_ConstantRange));
    int key = ui.evaluating;
    if (object_p cstobj = constant::do_key(constant::constants, key))
        if (constant_p cst = cstobj->as<constant>())
            if (algebraic_p range = cst->range())
                if (rt.push(range))
                    return OK;
    if (!rt.error())
        rt.type_error();
    return ERROR;
}


INSERT_BODY(constant_menu_range)
// ----------------------------------------------------------------------------
//   Insert the range associated to a constant
// ----------------------------------------------------------------------------
{
    int key = ui.evaluating;
    if (object_p cstobj = constant::do_key(constant::constants, key))
        if (constant_p cst = cstobj->as<constant>())
            if (object_p range = cst->range())
                return ui.insert_object(range, " ", " ");
    return ERROR;
}


HELP_BODY(constant_menu_range)
// ----------------------------------------------------------------------------
//   Put the help for a given constant name
// ----------------------------------------------------------------------------
{
    return constant_menu_name::do_help(nullptr);
}


MENU_BODY(ConstantsMenu)
// ----------------------------------------------------------------------------
//   The constants menu is dynamically populated
// ----------------------------------------------------------------------------
{
    bool ok = constant::do_collection_menu(constant::constants, mi);
    if (ok)
        items(mi,
              "Ⓒ",              ID_SelfInsert,
              "Const",          ID_Const);
    return ok;
}


utf8 constant_menu::name(id type, size_t &len)
// ----------------------------------------------------------------------------
//   Return the name for a menu entry
// ----------------------------------------------------------------------------
{
    return do_name(constant::constants, type, len);
}


COMMAND_BODY(Pi)
// ----------------------------------------------------------------------------
//   Return the value of constant pi
// ----------------------------------------------------------------------------
{
    if (algebraic_p pi = constant::lookup("π"))
    {
        if (Settings.NumericalConstants() || Settings.NumericalResults())
            pi = constant_p(pi)->value();
        if (pi && rt.push(pi))
            return OK;
    }
    return ERROR;
}


COMMAND_BODY(EulerianNumber)
// ----------------------------------------------------------------------------
//   Return the value of constant e
// ----------------------------------------------------------------------------
{
    if (algebraic_p e = constant::lookup("e"))
    {
        if (Settings.NumericalConstants() || Settings.NumericalResults())
            e = constant_p(e)->value();
        if (e && rt.push(e))
            return OK;
    }
    return ERROR;
}


COMMAND_BODY(Infinity)
// ----------------------------------------------------------------------------
//   Return the value of positive infinity
// ----------------------------------------------------------------------------
{
    if (object_p inf = rt.infinity(false))
        if (rt.push(inf))
            return OK;
    return ERROR;
}


COMMAND_BODY(NegativeInfinity)
// ----------------------------------------------------------------------------
//   Return the value of negative infinity
// ----------------------------------------------------------------------------
{
    if (object_p inf = rt.infinity(true))
        if (rt.push(inf))
            return OK;
    return ERROR;
}


FUNCTION_BODY(ConstantName)
// ----------------------------------------------------------------------------
//   Put the name of a constant on the stack
// ----------------------------------------------------------------------------
{
    utf8   name = nullptr;
    size_t sz   = 0;
    switch (x->type())
    {
#define CASE(c)    case ID_##c: name = c##_p(+x)->name(&sz); break
        CASE(constant);
        CASE(equation);
        CASE(xlib);
        CASE(standard_uncertainty);
        CASE(relative_uncertainty);
#undef CASE
    default: rt.type_error();
    }
    if (name)
        if (text_p sym = text::make(name, sz))
            return sym;
    if (!rt.error())
        rt.invalid_constant_error();
    return nullptr;
}


FUNCTION_BODY(ConstantValue)
// ----------------------------------------------------------------------------
//   Put the value of a constant on the stack
// ----------------------------------------------------------------------------
{
    object_p value = nullptr;
    switch (x->type())
    {
#define CASE(c)    case ID_##c: value = c##_p(+x)->value(); break
        CASE(constant);
        CASE(equation);
        CASE(xlib);
        CASE(standard_uncertainty);
        CASE(relative_uncertainty);
#undef CASE
    default:
        rt.type_error();
    }
    if (value)
        return algebraic_p(value);
    return nullptr;
}


FUNCTION_BODY(ConstantRange)
// ----------------------------------------------------------------------------
//   Put the range associated to a constant on the stack
// ----------------------------------------------------------------------------
{
    if (constant_p cst = x->as<constant>())
        if (algebraic_p value = cst->range())
            return value;
    if (!rt.error())
        rt.type_error();
    return nullptr;
}


COMMAND_BODY(Const)
// ----------------------------------------------------------------------------
//   Evaluate a library constant
// ----------------------------------------------------------------------------
{
    return constant::lookup_command(constant::constants, true);
}


COMMAND_BODY(StandardUncertainty)
// ----------------------------------------------------------------------------
//   Evaluate the standard uncertainty for a library constant
// ----------------------------------------------------------------------------
{
    return constant::lookup_command(standard_uncertainty::standard, true);
}


COMMAND_BODY(RelativeUncertainty)
// ----------------------------------------------------------------------------
//   Evaluate the relative uncertainty for a library constant
// ----------------------------------------------------------------------------
{
    return constant::lookup_command(relative_uncertainty::relative, true);
}


COMMAND_BODY(Constants)
// ----------------------------------------------------------------------------
//   Select the mathematics constants menu
// ----------------------------------------------------------------------------
{
    if (object_p menu = constant::lookup_menu(constant::constants,
                                              "Mathematics"))
        return menu->evaluate();
    rt.invalid_constant_error();
    return ERROR;
}



// ============================================================================
//
//   Constant definitions - Algebrified and in conformity with CODATA2022
//
// ============================================================================
//
//  The HP48 constants are quite outdated. A lot of progress happened in the
//  field of physics since then. This file reflects this progress.
//
//  In particular, physical constants now have uncertainty values, and
//  they are connected to one another according to the laws of physics.
//  As a result, many constants are now treated as *fundamental* that we obtain
//  from measurements, while others are *derived*, i.e. *computed* from the
//  value of measured constants. This ensures that better measurements will
//  automatically improve the value of computed constants. This process is
//  what we call "algebrified constants" in the comment above.
//

static const cstring basic_constants[] =
// ----------------------------------------------------------------------------
//   List of basic constants (including standard and relative uncertainty)
// ----------------------------------------------------------------------------
//   Revision: 2026-05-11  Jean Wilson (calculations & references)
//                         with the aid of Claude's AI
//
//   clang-format off
{
    // Nominal reference values: OS84-Constants-Requirements.xlsx, CR-00009.
    // Empty-name entries reserve original serialized indices; they are not selectable.
    // All scientific reference evidence and uncertainty metadata remain in the workbook.

    "Mathematics", nullptr,
    "π", "3.14159",
    "e", "2.71828",
    "ⅈ", "0+ⅈ1",
    "∞", "9.99999E999999",
    "?", "Undefined",
    "ⅉ", "0+ⅈ1",
    "rad", "1_r",
    "twoπ", "6.28318530717958647692529_r",
    "angl", "180_°",
    "−∞", "-9.99999E999999",
    "τ", "6.28318530717958647692529_r",
    "γ", "0.5772156649015328606065120900824024",
    "ϕ", "1.618033988749894848204586834365638",
    "Gⓒ", "9.159655941772190150546035149323841E-1",
    "K₀", "2.685452001065306445309714835481796",
    "Fα", "2.502907875095892822283902873218216",
    "Fδ", "4.669201609102990671853203820466202",
    "δₛ", "2.414213562373095048801688724209698",

    "Chemistry", nullptr,
    "NA", "6.02214076E23_mol⁻¹",
    "k", "1.380649E-23_J/K",
    "Vm", "0.0224139695450141377350111_m^3/mol",
    "R", "8.31446261815324_J/(mol*K)",
    "F", "96485.3321233100184_C/mol",
    "StdT", "273.15_K",
    "StdP", "101.325_kPa",
    "Mu", "1.00000000105_g/mol",
    "MC12", "12.0000000126_g/mol",
    "Da", "1.66053906892E-27_kg",
    "n0", "2.68678011179844382244815E+25_m^-3",
    "SoR", "-1.16487052149",
    "kq", "0.0000861733326214517743366366_V/K",

    "Physics", nullptr,
    "ⅉ", "0+ⅈ1",
    "c", "299792458_m/s",
    "G", "6.67430E-11_m^3/(s²*kg)",
    "g", "9.80665_m/s²",
    "σ", "5.67037441918442945397100E-8_W/(m²*K^4)",
    "ε₀", "8.8541878188E-12_F/m",
    "μ₀", "1.25663706127E-6_H/m",
    "ke", "8987551786.2_N*(m/C)²",
    "Z₀", "376.730313412_Ω",
    "ε₀q", "55263493.618_F/(m*C)",
    "qε₀", "1.4185972836E-30_F*C/m",
    "I₀", "1E-12_W/m²",

    "Electromagnetism", nullptr,
    "qe", "1.602176634E-19_C",
    "R∞", "10973731.568157_m⁻¹",
    "λ₀", "1239.84198433200262237753_nm",
    "f₀", "241798924208491.816223829_Hz",
    "ge", "-2.00231930436092",
    "qme", "175882000838_C/kg",
    "μe", "-9.2847646917E-24_J/T",
    "μeμB", "-1.00115965218046",
    "μp", "1.41060679545E-26_J/T",
    "μn", "-9.6623653E-27_J/T",
    "μμ", "-4.49044830E-26_J/T",
    "μB", "9.2740100657E-24_J/T",
    "μN", "5.0507837393E-27_J/T",
    "γe", "1.76085962784E11_1/(s*T)",
    "γp", "2.6752218708E8_1/(s*T)",
    "γn", "1.83247174E8_1/(s*T)",
    "c1", "3.74177185219275801136716E-16_W*m²",
    "c2", "0.0143877687750393380214667_m*K",
    "c3", "2.89777195518517266147861_mm*K",
    "c3f", "0.0587892575764682494660613_THz/K",
    "Rk", "25812.8074593045066600455_Ω",
    "G0", "0.0000774809172986365064668082_S",
    "G0F", "1.1663787E-5_GeV^-2",
    "ø", "2.06783384846192932308112E-15_Wb",
    "KJ", "483597848416983.632447658_Hz/V",
    "Kc", "3.6369475467E-4_m²/s",

    "Quantum", nullptr,
    "h", "6.62607015E-34_J*s",
    "ℏ", "1.05457181764615639126243E-34_J*s",
    "α", "7.2973525643E-3",
    "ΔfCs", "9192631770_Hz",
    "θw", "28.18_°",
    "Lpl", "1.616255E-35_m",
    "Tpl", "5.391247E-44_s",
    "Mpl", "2.176434E-8_kg",
    "Epl", "1.220890E19_GeV",
    "T°pl", "1.416784E32_K",
    "qpl", "1.8755460384E-18_C",
    "ppl", "6.524786_kg·m/s",
    "Fpl", "1.210256E+44_N",
    "ρvpl", "5.15485E+96_kg/m³",
    "Eh", "4.3597447222060E-18_J",

    "Mass", nullptr,
    "u", "1.66053906892E-27_kg",
    "uc²", "1.49241808768E-10_J",
    "me", "9.1093837139E-31_kg",
    "mn", "1.67492750056E-27_kg",
    "mp", "1.67262192595E-27_kg",
    "mH", "1.00782503223_u",
    "mD", "2.01410177812_u",
    "mT", "3.0160492779_u",
    "mHe", "4.00260325413_u",
    "mμ", "0.1134289257_u",
    "mτ", "1.90754_u",
    "mpme", "1836.152673426",
    "mnmp", "1.00137841946",
    "Are", "5.485799090441E-4",
    "mQtop", "172.60_GeV",
    "mQbot", "4.186_GeV",
    "mQcha", "1.2729_GeV",
    "mQstr", "92.9_MeV",
    "mQdwn", "4.70_MeV",
    "mQup", "2.16_MeV",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "mHig", "125.13_GeV",
    "mW", "80.3625_GeV",
    "mZ°", "91.1879_GeV",

    "Size", nullptr,
    "re", "2.8179403205E-15_m",
    "rp", "8.4075E-16_m",
    "a0", "0.0529177210544_nm",

    "Scattering", nullptr,
    "σe", "6.6524587051E-29_m²",
    "λc", "0.00242631023538_nm",
    "λcp", "1.32140985360E-15_m",
    "λcn", "1.31959090382E-15_m",
    "λcμ", "1.173444110E-14_m",
    "λcτ", "6.97771E-16_m",

    "Astronomy", nullptr,

    "Astronomy/Mercury", nullptr,
    "GM☿", "22031868551000.000000_m³/s²",
    "M☿", "3.30103E23_kg",
    "Req☿", "2440.53_km",
    "Rp☿", "2438.3_km",
    "f☿", "0.0009",
    "ρv☿", "5.4289_g/cm³",
    "g☿", "3.70_m/s²",
    "Ve☿", "4.25_km/s",
    "Prot☿", "5067031.6800_s",
    "Porb☿", "7600543.819920000_s",
    "ωrot☿", "0.00000124001_r/s",
    "ϵ☿", "0.034_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Venus", nullptr,
    "GM♀", "324858592000000.000000_m³/s²",
    "M♀", "4.86731E24_kg",
    "Req♀", "6051.8_km",
    "Rp♀", "6051.8_km",
    "f♀", "0.000",
    "ρv♀", "5.243_g/cm³",
    "g♀", "8.87_m/s²",
    "Ve♀", "10.36_km/s",
    "Prot♀", "20996755.200_s",
    "Porb♀", "19414149.0521760000_s",
    "ωrot♀", "-2.99246E-7_r/s",
    "ϵ♀", "177.36_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Earth", nullptr,
    "GM♁", "398600435507000.000000_m³/s²",
    "M♁", "5.97217E24_kg",
    "Req♁", "6378.1366_km",
    "Rp♁", "6356.8_km",
    "f♁", "0.00335281066474748071984553",
    "ρv♁", "5.5134_g/cm³",
    "g♁", "9.80_m/s²",
    "Ve♁", "11.19_km/s",
    "Prot♁", "86164.10035200_s",
    "Porb♁", "31558149.102240000_s",
    "ωrot♁", "0.000072921150_r/s",
    "ϵ♁", "23.439281_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "a♁GPS", "6378137_m",
    "f♁GPS", "0.00335281066474748071984553",
    "ω♁GPS", "7.292115E-5_r/s",
    "GM♁GPS", "3.986004418E14_m³/s²",
    "e12♁GPS", "0.00669437999014131699613723",
    "e22♁GPS", "0.00673949674227643495478216",
    "Ytrop♁", "365.24219_d",
    "YJul♁", "365.25_d",
    "YGreg♁", "365.2425_d",

    "Astronomy/Moon", nullptr,
    "GM☽", "4902800118000.000000_m³/s²",
    "M☽", "7.346E22_kg",
    "Req☽", "1738.1_km",
    "Rp☽", "1736.0_km",
    "f☽", "0.0012",
    "ρv☽", "3344_kg/m³",
    "g☽", "1.62_m/s²",
    "Ve☽", "2380_m/s",
    "Prot☽", "2360592_s",
    "Porb☽", "2360594.88_s",
    "ωrot☽", "0.00000266170_r/s",
    "ϵ☽", "6.68_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Mars", nullptr,
    "GM♂", "42828373620000.00000_m³/s²",
    "M♂", "6.41691E23_kg",
    "Req♂", "3396.19_km",
    "Rp♂", "3376.2_km",
    "f♂", "0.00589",
    "ρv♂", "3.9340_g/cm³",
    "g♂", "3.71_m/s²",
    "Ve♂", "5.03_km/s",
    "Prot♂", "88642.66406400_s",
    "Porb♂", "59355036.221760000_s",
    "ωrot♂", "0.0000708821804_r/s",
    "ϵ♂", "25.19_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Jupiter", nullptr,
    "GM♃", "126686531900000000.0_m³/s²",
    "M♃", "1.898125E27_kg",
    "Req♃", "71492_km",
    "Rp♃", "66854_km",
    "f♃", "0.06487",
    "ρv♃", "1.3262_g/cm³",
    "g♃", "24.79_m/s²",
    "Ve♃", "60.20_km/s",
    "Prot♃", "35729.85600_s",
    "", "0", // Retired catalog slot
    "ωrot♃", "0.00017585_r/s",
    "ϵ♃", "3.13_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Saturn", nullptr,
    "GM♄", "37931206230000000.00_m³/s²",
    "M♄", "5.68317E26_kg",
    "Req♄", "60268_km",
    "Rp♄", "54364_km",
    "f♄", "0.09796",
    "ρv♄", "0.6871_g/cm³",
    "g♄", "10.44_m/s²",
    "Ve♄", "36.09_km/s",
    "Prot♄", "38362.46400_s",
    "", "0", // Retired catalog slot
    "ωrot♄", "0.00016378_r/s",
    "ϵ♄", "26.73_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Uranus", nullptr,
    "GM⛢", "5793951300000000.0_m³/s²",
    "M⛢", "8.68099E25_kg",
    "Req⛢", "25559_km",
    "Rp⛢", "24973_km",
    "f⛢", "0.02293",
    "ρv⛢", "1.270_g/cm³",
    "g⛢", "8.87_m/s²",
    "Ve⛢", "21.38_km/s",
    "Prot⛢", "62063.71200_s",
    "", "0", // Retired catalog slot
    "ωrot⛢", "-0.00010124_r/s",
    "ϵ⛢", "97.77_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Neptune", nullptr,
    "GM♆", "6835099970000000.00_m³/s²",
    "M♆", "1.024092E26_kg",
    "Req♆", "24764_km",
    "Rp♆", "24341_km",
    "f♆", "0.01708",
    "ρv♆", "1.638_g/cm³",
    "g♆", "11.15_m/s²",
    "Ve♆", "23.56_km/s",
    "Prot♆", "57996.00000_s",
    "Porb♆", "5200418560.0320000_s",
    "ωrot♆", "0.00010834_r/s",
    "ϵ♆", "28.32_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Pluto", nullptr,
    "GM♇", "975500000000.000000_m³/s²",
    "M♇", "1.30246E22_kg",
    "Req♇", "1188.3_km",
    "Rp♇", "1188_km",
    "f♇", "0.0000",
    "ρv♇", "1.853_g/cm³",
    "g♇", "0.62_m/s²",
    "Ve♇", "1.21_km/s",
    "Prot♇", "551854.0800_s",
    "Porb♇", "7823780704.4400000_s",
    "ωrot♇", "-0.000011386_r/s",
    "ϵ♇", "119.51_°",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Astronomy/Sun", nullptr,
    "M☉", "1.988400E30_kg",
    "GM☉", "1.3271244E20_m³/s²",
    "L☉", "3.828E26_W",
    "Req☉", "695700_km",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "ρv☉", "1408_kg/m³",
    "g☉", "274.0_m/s²",
    "Ve☉", "617.6_km/s",
    "Prot☉", "2192832_s",
    "ωrot☉", "0.0000028653_r/s",

    "Astronomy/Cosmology", nullptr,
    "Λ", "1.089E-52_1/m²",
    "H₀", "67.36_km/(s·Mpc)",
    "ωb", "0.02237",
    "ωc", "0.1200",
    "100θ*", "1.04110",
    "τr", "0.0544",
    "ns", "0.9649",
    "(ln(10¹⁰As))", "3.044",
    "MG", "1.5E12_M☉",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "D●SgrA*", "8277_pc",
    "R●SgrA*", "1.269e+7_km",
    "M●SgrA*", "4.297E6_M☉",
    "MNGC224", "1.4E12_M☉",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "DNGC224", "761_kpc",
    "GM★Vega", "3.05E+20_m³/s²",
    "L★Vega", "1.42E+28_W",

    "Materials", nullptr,

    "Materials/Dry Air", nullptr,
    "ρvAir", "1.2929821_kg/m³",
    "nAir", "1.000292423",
    "cpAir", "1006.3739_J/(kg*K)",
    "cvAir", "717.97156_J/(kg*K)",
    "γAir", "1.4016905",
    "RAir", "287.06096_J/(kg*K)",
    "εAir", "8.8592e-12_F/m",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/N2", nullptr,
    "ρvN2", "1.2503861_kg/m³",
    "cpN2", "1041.419_J/(kg*K)",
    "cvN2", "742.88482_J/(kg*K)",
    "γN2", "1.401858",
    "RN2", "296.803_J/(kg*K)",
    "εN2", "8.8593008E-12_F/m",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/O2", nullptr,
    "ρvO2", "1.4290328_kg/m³",
    "cpO2", "916.71102_J/(kg*K)",
    "cvO2", "655.22125_J/(kg*K)",
    "γO2", "1.3990862",
    "RO2", "259.837_J/(kg*K)",
    "εO2", "8.8588582E-12_F/m",
    "μO2", "1.2566393e-6_H/m",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/Argon", nullptr,
    "ρvAr", "1.7839561_kg/m³",
    "cpAr", "520.33_J/(kg*K)",
    "cvAr", "312.20_J/(kg*K)",
    "γAr", "1.66666666666666666666667",
    "RAr", "208.13_J/(kg*K)",
    "εAr", "8.8591632E-12_F/m",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/CO2", nullptr,
    "ρvCO2", "1.9768127_kg/m³",
    "cpCO2", "852.62329_J/(kg*K)",
    "cvCO2", "659.34744_J/(kg*K)",
    "γCO2", "1.293132",
    "RCO2", "188.924_J/(kg*K)",
    "εCO2", "8.8616845E-12_F/m",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/H2O", nullptr,
    "ρvH2O", "998.20715_kg/m³",
    "nH2O", "1.33336",
    "cpH2O", "4184.0509_J/(kg*K)",
    "ρH2O", "181800_Ω·m",

    "Materials/Silicon", nullptr,
    "ρvSi", "2330_kg/m³",
    "nSi", "3.53",
    "cpSi", "703_J/(kg*K)",
    "εsi", "11.9",
    "", "0", // Retired catalog slot

    "Materials/SiO2", nullptr,
    "ρvSiO2", "2200_kg/m³",
    "nSiO2", "1.45840",
    "cpSiO2", "770_J/(kg*K)",
    "εox", "3.9",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/BK7 Glass", nullptr,
    "ρvBK7", "2510_kg/m³",
    "nBK7", "1.51680",
    "cpBK7", "858_J/(kg*K)",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/Al2O3 Sapphire", nullptr,
    "ρvAl2O3", "3970_kg/m³",
    "", "0", // Retired catalog slot
    "cpAl2O3", "763_J/(kg*K)",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/CaF2", nullptr,
    "ρvCaF2", "3180_kg/m³",
    "nCaF2", "1.43381",
    "cpCaF2", "854_J/(kg*K)",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/C Diamond", nullptr,
    "ρvC", "3510_kg/m³",
    "nC", "2.4175",
    "cpC", "502_J/(kg*K)",
    "", "0", // Retired catalog slot
    "", "0", // Retired catalog slot

    "Materials/Al Metal", nullptr,
    "ρvAl", "2699_kg/m³",
    "cpAl", "893_J/(kg*K)",

    "Materials/Cu Metal", nullptr,
    "ρvCu", "8960_kg/m³",
    "cpCu", "384_J/(kg*K)",

    "Materials/Fe Metal", nullptr,
    "ρvFe", "7874_kg/m³",
    "cpFe", "447.0_J/(kg*K)",

    "Computing", nullptr,
    "No", "False",
    "Yes", "True",
    "UnixEpoch", "19700101_date",
    "SinclairZX81RAM", "1_KiB",
    "PageSize", "4_KiB",
    "", "0", // Retired catalog slot

};
// ------------------------------------------------------------------------
//   References are in constants.md — Bibliographic references section
//   CR-00009 catalog: 333 active compiled entries and five shipped CSV entries.
//   108 reserved, nameless compiled indices are not selectable constants.
//   Native special values remain evaluated by their existing mechanisms.
// ------------------------------------------------------------------------
//   clang-format on


static runtime &invalid_constant_error()
// ----------------------------------------------------------------------------
//    Return the error message for invalid constants
// ----------------------------------------------------------------------------
{
    return rt.invalid_constant_error();
}


static bool show_builtin_constants()
// ----------------------------------------------------------------------------
//   Check if we show the builtin constants
// ----------------------------------------------------------------------------
{
    return Settings.ShowBuiltinConstants();
}


const constant::config constant::constants =
// ----------------------------------------------------------------------------
//  Define the configuration for the constants
// ----------------------------------------------------------------------------
{
    .menu_help     = " constants",
    .help          = " constant",
    .prefix        = U'Ⓒ',
    .type          = ID_constant,
    .first_menu    = ID_ConstantsMenu00,
    .last_menu     = ID_ConstantsMenu99,
    .name          = ID_constant_menu_name,
    .value         = ID_constant_menu_value,
    .command       = ID_object,
    .file          = "config/constants.csv",
    .library       = "library",
    .builtins      = basic_constants,
    .nbuiltins     = sizeof(basic_constants) / sizeof(*basic_constants),
    .vlabel        = "Value",
    .clabel        = nullptr,
    .error         = invalid_constant_error,
    .show_builtins = show_builtin_constants,
    .stack_prefix  = false,
    .ignore_case   = false,
};


object::result constant::do_parsing(config_r cfg, parser &p)
// ----------------------------------------------------------------------------
//    Try to parse this as a constant
// ----------------------------------------------------------------------------
{
    utf8    source = p.source;
    size_t  max    = p.length;
    size_t  parsed = 0;

    // First character must be a constant marker
    unicode cp     = utf8_codepoint(source);
    bool    needed = cp == cfg.prefix;
    if (!needed && unit::mode)
        return SKIP;
    if (needed)
        parsed = utf8_next(source, parsed, max);
    size_t first = parsed;

    // Other characters must be alphabetic
    while (parsed < max && is_valid_in_constant_name(source + parsed))
        parsed = utf8_next(source, parsed, max);
    if (parsed <= first)
        return SKIP;
    if (!needed)
    {
        // Check if the name exists in the current directory, prefer it if so
        if (symbol_p sym = directory::lookup_all(source, parsed))
        {
            p.length = parsed;
            p.out    = sym;
            return OK;
        }

        // Never use a constant in an assignent
        size_t remain  = max - parsed;
        size_t next    = parsed + utf8_skip_whitespace(source + parsed, remain);
        if (next < max)
        {
            unicode cp   = utf8_codepoint(source + next);
            bool    ineq = p.precedence;
            if (cp == '_'                               // Units
                || (!ineq && cp == '=')                 // X=0 (assignment)
                || (ineq && (cp == '(' ||               // 'F(...)'
                             (cp =='\'' && p.quoted)))) // 'A'
                return SKIP;
        }
    }

    size_t     len = parsed - first;
    constant_p cst = do_lookup(cfg, source + first, len, needed);
    p.length       = parsed;
    p.out          = cst;
    return cst ? OK : needed ? ERROR : SKIP;
}


size_t constant::do_rendering(config_r cfg, constant_p o, renderer &r)
// ----------------------------------------------------------------------------
//   Rendering of a constant
// ----------------------------------------------------------------------------
{
    constant_g cst = o;
    size_t     len = 0;
    utf8       txt = nullptr;
    txt = cst->do_name(cfg, &len);
    if (r.editing() || cfg.stack_prefix)
        r.put(cfg.prefix);
    if (txt)
        r.put(txt, len);
    else
        r.put("<unavailable>");
    return r.size();
}


constant_p constant::do_lookup(config_r cfg, utf8 txt, size_t len, bool error)
// ----------------------------------------------------------------------------
//   Scan the table and file to see if there is matching constant
// ----------------------------------------------------------------------------
{
    if (unit::mode)
        return nullptr;

    gcutf8    name     = txt;
    unit_file cfile(cfg.file);
    size_t    maxb     = cfg.nbuiltins;
    auto      builtins = cfg.builtins;
    utf8      ctxt     = nullptr;
    size_t    clen     = 0;
    uint      idx      = 0;
    bool      icase    = cfg.ignore_case && Settings.IgnoreSymbolCase();
    settings::SaveIgnoreSymbolCase isc(icase);

    // Check in-file constants
    if (cfile.valid())
    {
        cfile.seek(0);
        while (cfile.next(true))                        // Category
        {
            while (symbol_p cname = cfile.next(false))
            {
                ctxt = cname->value(&clen);

                // Constant name comparison is case-sensitive
                if (clen && len == clen && symbol::compare(name, ctxt, len) == 0)
                    return constant::make(cfg.type, idx);
                idx++;
            }
        }
    }

    // Check built-in constants
    for (size_t b = 0; b < maxb; b += 2)
    {
        if (builtins[b+1] && *builtins[b+1])
        {
            ctxt = utf8(builtins[b]);
            if (*ctxt && strlen(cstring(ctxt)) == len && symbol::compare(ctxt, name, len) == 0)
                return constant::make(cfg.type, idx);
            idx++;
        }
    }

    if (error)
        cfg.error().source(name, len);
    return nullptr;
}


utf8 constant::do_name(config_r cfg, size_t *len) const
// ----------------------------------------------------------------------------
//   Return the name for the constant
// ----------------------------------------------------------------------------
{
    unit_file cfile(cfg.file);
    size_t    maxb     = cfg.nbuiltins;
    auto      builtins = cfg.builtins;
    cstring   ctxt     = nullptr;
    uint      idx      = index();

    // Check in-file constants
    if (cfile.valid())
    {
        cfile.seek(0);
        while (cfile.next(true))                        // Category
        {
            while (symbol_p sym = cfile.next(false))
            {
                if (!idx)
                {
                    size_t size = 0;
                    utf8 name = sym->value(&size);
                    if (len)
                        *len = size;
                    return size ? name : nullptr;
                }
                idx--;
            }
        }
    }

    // Check built-in constants
    for (size_t b = 0; b < maxb; b += 2)
    {
        if (builtins[b+1] && *builtins[b+1])
        {
            ctxt = builtins[b];
            if (!idx)
            {
                if (len)
                    *len = strlen(ctxt);
                return *ctxt ? utf8(ctxt) : nullptr;
            }
            idx--;
        }
    }
    return nullptr;
}


object_p constant::do_value(config_r cfg) const
// ----------------------------------------------------------------------------
//   Lookup a built-in constant
// ----------------------------------------------------------------------------
{
    unit_file cfile(cfg.file);
    size_t    maxb     = cfg.nbuiltins;
    auto      builtins = cfg.builtins;
    symbol_g  csym     = nullptr;
    symbol_g  cname    = nullptr;
    size_t    clen     = 0;
    uint      idx      = index();

    settings::SaveAutomaticConstants sac(false);
    settings::SaveAutomaticXLibs     sax(false);

    // Check in-file constants
    if (cfile.valid())
    {
        cfile.seek(0);
        while (cfile.next(true))                        // Category
        {
            uint position = cfile.position();
            while (symbol_p sym = cfile.next(false))
            {
                if (!idx)
                {
                    cname = sym;
                    utf8 ctxt = sym->value(&clen);
                    if (!clen)
                    {
                        cfg.error();
                        return nullptr;
                    }
                    cfile.seek(position);
                    csym = cfile.lookup(ctxt, clen, false, false);
                    break;
                }
                position = cfile.position();
                idx--;
            }
            if (csym)
                break;
        }
    }

    // Check built-in constants
    for (size_t b = 0; !csym && b < maxb; b += 2)
    {
        if (builtins[b+1] && *builtins[b+1])
        {
            if (!idx)
            {
                if (!*builtins[b])
                {
                    cfg.error();
                    return nullptr;
                }
                cname = symbol::make(builtins[b]);
                csym = symbol::make(builtins[b+1]);
                break;
            }
            idx--;
        }
    }

    // If we found a definition, use that
    if (csym)
    {
        // Special cases for pi and e where we have built-in constants
        if (cname->matches("π"))
            return decimal::pi();
        else if (cname->matches("e"))
            return decimal::e();

        utf8 cdef = csym->value(&clen);
        if (*cdef == '=')
        {
            if (text_g filename = clen>1 ? text::make(cdef+1, clen-1) : cname)
                if (files_g disk = files::make(cfg.library))
                    if (object_p obj = disk->recall(filename))
                        return obj;
        }
        else
        {
            error_save esave;
            if (object_p obj = object::parse(cdef, clen))
                return obj;
        }
    }
    cfg.error();
    return nullptr;
}


utf8 constant::do_instance_help(constant::config_r cfg) const
// ----------------------------------------------------------------------------
//   Generate the help topic for a given constant menu
// ----------------------------------------------------------------------------
{
    static char buf[64];
    size_t      len  = 0;
    utf8        base = do_name(cfg, &len);
    if (!base)
        return utf8("Constants");
    snprintf(buf, sizeof(buf), "%.*s%s", int(len), base, cfg.help);
    return utf8(buf);
}





// ============================================================================
//
//   Build a constants menu
//
// ============================================================================
//
//   In the following, we skip menus beginning with `=`
//   That feature is used by the `=Cycle` menu in config/units.csv,
//   which describes unit cycles but should not show in units menu

// CR-00001: display-only aliases for the exact approved stock catalog.
// Inline character arrays give each alias its own address. Reverse lookup
// uses that address, never spelling, so user CSV labels are not reinterpreted.
struct catalog_label_alias
{
    cstring canonical;
    char display[16];
};

static const catalog_label_alias constants_folders[] =
{
    { "Mathematics", "Math" },
    { "Chemistry", "Chem" },
    { "Electromagnetism", "EM" },
    { "Quantum", "Quant" },
    { "Scattering", "Scatt" },
    { "Astronomy", "Astron" },
    { "Astronomy/Mercury", "Merc" },
    { "Astronomy/Neptune", "Nept" },
    { "Astronomy/Cosmology", "Cosmol" },
    { "Materials", "Mater" },
    { "Materials/BK7 Glass", "BK7" },
    { "Materials/Al2O3 Sapphire", "α-Al₂O₃" },
    { "Materials/C Diamond", "Dia" },
    { "Materials/Al Metal", "Al" },
    { "Materials/Cu Metal", "Cu" },
    { "Materials/Fe Metal", "Fe" },
    { "Computing", "Compu" },
};

static const catalog_label_alias constants_entries[] =
{
    { "e12♁GPS", "e²GPS" },
    { "e22♁GPS", "e′²GPS" },
    { "(ln(10¹⁰As))", "logA" },
    { "MNGC224", "MM31" },
    { "DNGC224", "D(M31)" },
    { "GM★Vega", "GM Vega" },
    { "UnixEpoch", "Epoch" },
    { "SinclairZX81RAM", "ZX81RAM" },
};

static const catalog_label_alias equations_folders[] =
{
    { "Beam&Col", "ColBm" },
    { "Force&E", "F&E" },
    { "ModPhys", "ModPh" },
    { "NucPhys", "NuclPh" },
};

static const catalog_label_alias equations_entries[] =
{
    { "RelativityMassEnergy", "E=mc²" },
    { "SimShear", "Sim V" },
    { "CantSlope", "Cant θ" },
    { "CantShear", "Cant V" },
    { "Ohm&Pwr", "OhmPwr" },
    { "Res&Cond", "ResCond" },
    { "Ser/Par R", "Rs/Rp" },
    { "Ser/Par C", "Cs/Cp" },
    { "E-Density", "EDensity" },
    { "PresDepth", "PDepth" },
    { "CentForce", "CentF" },
    { "IsoTherm", "Isotherm" },
    { "KinTheory", "KinTheor" },
    { "ThermExp", "CTE" },
    { "CondConv", "U-value" },
    { "BlackBody", "BBR" },
    { "WireForce", "F Wires" },
    { "Cyclotron", "Cycl" },
    { "LinMotion", "Linear" },
    { "Projectile", "Proj" },
    { "AngMotion", "Angular" },
    { "CircMotion", "Circular" },
    { "EscOrbVel", "ve/vo" },
    { "MassSprg", "Spring" },
    { "TorsPend", "Torsion" },
    { "UndrDamp", "UD" },
    { "Parallelep", "Cuboid" },
    { "TransWave", "TW" },
    { "LongWave", "LW" },
    { "SoundWave", "Sound" },
    { "StandWave", "Standing" },
    { "SoundHarm", "Harmonic" },
    { "BeatAcous", "Beats" },
    { "SpaceCon", "L=L₀/γ" },
    { "LongDopp", "DopplerL" },
    { "TransDopp", "DopplerT" },
    { "LightProp", "Light" },
    { "PhotoElec", "hf−φ" },
    { "DeBroglie", "λ=h/p" },
};

template <size_t N>
static cstring catalog_display(cstring name, const catalog_label_alias (&aliases)[N])
{
    for (const auto &a : aliases)
        if (strcmp(name, a.canonical) == 0)
            return a.display;
    return name;
}

static cstring catalog_folder_label(constant::config_r cfg, cstring path)
{
    cstring label = path;
    if (cfg.type == object::ID_constant)
        label = catalog_display(path, constants_folders);
    else if (cfg.type == object::ID_equation)
        label = catalog_display(path, equations_folders);
    if (label == path)
        if (cstring slash = strrchr(path, '/'))
            label = slash + 1;
    return label;
}

static cstring catalog_entry_label(constant::config_r cfg, cstring name)
{
    if (cfg.type == object::ID_constant)
        return catalog_display(name, constants_entries);
    if (cfg.type == object::ID_equation)
        return catalog_display(name, equations_entries);
    return name;
}

template <size_t N>
static cstring catalog_canonical(cstring label, const catalog_label_alias (&aliases)[N])
{
    for (const auto &a : aliases)
        if (label == a.display)
            return a.canonical;
    return label;
}

cstring constant::canonical_menu_label(cstring label, id action)
{
    if (action == ID_constant_menu_name)
        return catalog_canonical(label, constants_entries);
    if (action == ID_equation_menu_name)
        return catalog_canonical(label, equations_entries);
    return label;
}

// Empty CSV headers reserve retired category IDs. They are not top-level
// menu labels; unlike special '=' headers, they still occupy an ID.
static bool path_is_special(symbol_p sym)
{
    size_t len = 0;
    utf8 path = sym->value(&len);
    return len && *path == '=';
}

static bool path_top_level(cstring name)
// ----------------------------------------------------------------------------
//   True if name has no '/' (top-level category)
// ----------------------------------------------------------------------------
{
    return !strchr(name, '/');
}


static bool path_top_level(symbol_p sym)
// ----------------------------------------------------------------------------
//   True if name has no '/' (top-level category)
// ----------------------------------------------------------------------------
{
    size_t len = 0;
    utf8   txt = sym->value(&len);
    return len && !memchr(txt, '/', len);
}


static utf8 path_last_segment(utf8 path, size_t &len)
// ----------------------------------------------------------------------------
//   Return the final path segment (text after the last '/')
// ----------------------------------------------------------------------------
{
    size_t i = len;
    while (i-- > 0)
    {
        if (path[i] == '/')
        {
            len -= i + 1;
            return path + i + 1;
        }
    }
    return path;
}


static bool path_is_direct_child(utf8   child,
                                 size_t clen,
                                 utf8   parent,
                                 size_t plen)
// ----------------------------------------------------------------------------
//   True if child is parent + '/' + one segment (no further slashes)
// ----------------------------------------------------------------------------
{
    if (clen <= plen || memcmp(child, parent, plen) != 0 || child[plen] != '/')
        return false;
    utf8 rest = child + plen + 1;
    return !memchr(rest, '/', clen - plen - 1);
}


static utf8 path_for_menu(constant::config_r cfg,
                          object::id         menu,
                          size_t            *len = nullptr)
// ----------------------------------------------------------------------------
//   Return the full category path for a menu id
// ----------------------------------------------------------------------------
{
    uint      count = menu - cfg.first_menu;
    unit_file cfile(cfg.file);

    if (cfile.valid())
        while (symbol_p mname = cfile.next(true))
            if (!path_is_special(mname))
                if (!count--)
                    return mname->value(len);

    if (cfg.show_builtins())
    {
        size_t maxb     = cfg.nbuiltins;
        auto   builtins = cfg.builtins;
        for (size_t b = 0; b < maxb; b += 2)
        {
            if (!builtins[b + 1] || !*builtins[b + 1])
            {
                if (!count--)
                {
                    if (len)
                        *len = strlen(builtins[b]);
                    return utf8(builtins[b]);
                }
            }
        }
    }

    return nullptr;
}


static uint path_count_direct_children(constant::config_r cfg,
                                       utf8               parent,
                                       size_t             plen)
// ----------------------------------------------------------------------------
//   Count category headers that are direct children of parent
// ----------------------------------------------------------------------------
{
    gcutf8    gparent = parent;
    uint      count = 0;
    unit_file cfile(cfg.file);

    if (cfile.valid())
    {
        cfile.seek(0);
        while (symbol_p mname = cfile.next(true))
        {
            if (path_is_special(mname))
                continue;
            size_t mlen = 0;
            utf8   path = mname->value(&mlen);
            if (path_is_direct_child(path, mlen, gparent, plen))
                count++;
        }
    }

    if (!cfile.valid() || cfg.show_builtins())
    {
        size_t maxb     = cfg.nbuiltins;
        auto   builtins = cfg.builtins;
        for (size_t b = 0; b < maxb; b += 2)
        {
            if (!builtins[b + 1] || !*builtins[b + 1])
            {
                utf8   child = utf8(builtins[b]);
                size_t clen  = strlen(builtins[b]);
                if (path_is_direct_child(child, clen, gparent, plen))
                    count++;
            }
        }
    }

    return count;
}


utf8 constant_menu::do_name(constant::config_r cfg, id type, size_t &len)
// ----------------------------------------------------------------------------
//   Return the display name associated with the type
// ----------------------------------------------------------------------------
{
    if (utf8 path = path_for_menu(cfg, type, &len))
        if (len)
            return path_last_segment(path, len);
    return nullptr;
}


bool constant_menu::do_submenu(constant::config_r cfg, menu_info &mi) const
// ----------------------------------------------------------------------------
//   Load the menu from a file
// ----------------------------------------------------------------------------
{
    id     type    = this->type();
    size_t curlen  = 0;
    gcutf8 current = path_for_menu(cfg, type, &curlen);
    if (!current)
        return false;
    if (!curlen)
    {
        // A saved reference to a retired category must not expose stale keys.
        items_init(mi, 0);
        return false;
    }

    uint children = path_count_direct_children(cfg, current, curlen);
    if (children)
    {
        items_init(mi, children);
        uint idx = 0;
        unit_file cfile(cfg.file);
        if (cfile.valid())
        {
            cfile.seek(0);
            while (symbol_p mname = cfile.next(true))
            {
                if (path_is_special(mname))
                    continue;
                size_t mlen = 0;
                utf8   path = mname->value(&mlen);
                if (path_is_direct_child(path, mlen, current, curlen))
                {
                    path = path_last_segment(path, mlen);
                    symbol_p label = symbol::make(path, mlen);
                    items(mi, label, id(cfg.first_menu + idx));
                }
                idx++;
            }
        }
        if (!cfile.valid() || cfg.show_builtins())
        {
            size_t maxb     = cfg.nbuiltins;
            auto   builtins = cfg.builtins;
            for (size_t b = 0; b < maxb; b += 2)
            {
                if (!builtins[b + 1] || !*builtins[b + 1])
                {
                    utf8   child = utf8(builtins[b]);
                    size_t clen  = strlen(builtins[b]);
                    id     cid   = id(cfg.first_menu + idx);
                    if (path_is_direct_child(child, clen, current, curlen))
                        items(mi, catalog_folder_label(cfg, builtins[b]), cid);
                    idx++;
                }
            }
        }
        return true;
    }

    // Use the constants loaded from the constants file
    unit_file cfile(cfg.file);
    size_t    matching = 0;
    uint      position = 0;
    uint      count    = 0;
    id        menu     = cfg.first_menu;
    id        lastm    = cfg.last_menu;
    size_t    first    = 0;
    size_t    last     = cfg.nbuiltins;
    uint      slots    = 0;

    if (cfile.valid())
    {
        while (symbol_p mname = cfile.next(true))
        {
            if (path_is_special(mname))
                continue;
            if (menu == type)
            {
                position = cfile.position();
                while (symbol_p entry = cfile.next(false))
                {
                    size_t len = 0;
                    entry->value(&len);
                    if (len)
                        matching++;
                }
                menu = id(menu + 1);
                break;
            }
            menu = id(menu + 1);
            if (menu > lastm)
                break;
        }
    }

    // Disable built-in constants if we loaded a file
    if (!matching || cfg.show_builtins())
    {
        bool   found    = false;
        auto   builtins = cfg.builtins;
        size_t maxb     = cfg.nbuiltins;

        for (size_t b = 0; b < maxb; b += 2)
        {
            if (!builtins[b + 1] || !*builtins[b + 1])
            {
                if (found)
                {
                    last = b;
                    break;
                }
                if (menu == type)
                {
                    found = true;
                    first = b + 2;
                }
                menu = id(menu + 1);
                if (menu > lastm)
                    break;
            }
        }
        if (found)
        {
            slots = (last - first) / 2;
            for (uint i = 0; i < slots; i++)
                if (*builtins[first + 2 * i])
                    count++;
        }
    }

    uint planes   = 1 + !!cfg.value + !!cfg.command;
    items_init(mi, count + matching, planes, 1);

    // Insert the built-in constants after the ones from the file
    uint skip     = mi.skip;
    id   ids[3]   = { cfg.name, cfg.value, cfg.command };
    auto builtins = cfg.builtins;

    for (uint plane = 0; plane < planes; plane++)
    {
        mi.plane  = plane;
        mi.planes = plane + 1;
        mi.index  = plane * ui.NUM_SOFTKEYS;
        mi.skip   = skip;
        id type = ids[plane];

        if (matching)
        {
            cfile.seek(position);

            if (plane)
            {
                cstring label = plane == 1 ? cfg.vlabel : cfg.clabel;
                while (symbol_p entry = cfile.next(false))
                {
                    size_t len = 0;
                    entry->value(&len);
                    if (len)
                        items(mi, label, type);
                }
            }
            else
            {
                uint entry_position = cfile.position();
                while (symbol_g mentry = cfile.next(false))
                {
                    uint next_position = cfile.position();
                    size_t len = 0;
                    mentry->value(&len);
                    if (len)
                    {
                        cstring label = cstring(+mentry);
                        if (cfg.type == ID_equation && curlen == 4 &&
                            memcmp(+current, "Phys", 4) == 0 &&
                            mentry->matches("RelativityMassEnergy"))
                        {
                            cfile.seek(entry_position);
                            size_t nlen = 0;
                            utf8 name = mentry->value(&nlen);
                            symbol_g def = cfile.lookup(name, nlen, false, false);
                            cfile.seek(next_position);
                            if (def && def->matches("'(E_J)=(m_kg)*Ⓒc^2'"))
                                label = catalog_entry_label(cfg, "RelativityMassEnergy");
                            else
                                label = cstring(+mentry);
                        }
                        items(mi, label, type);
                    }
                    entry_position = next_position;
                }
            }
        }
        for (uint i = 0; i < slots; i++)
        {
            if (!*builtins[first + 2 * i])
                continue;
            cstring label = plane == 1 ? cfg.vlabel
                          : plane == 2 ? cfg.clabel
                                       : catalog_entry_label(cfg, builtins[first + 2 * i]);
            items(mi, label, type);
        }
    }

    return true;
}


utf8 constant_menu::do_menu_help(constant::config_r cfg,
                                 constant_menu_p    cst) const
// ----------------------------------------------------------------------------
//   Generate the help topic for a given constant menu
// ----------------------------------------------------------------------------
{
    static char buf[64];
    size_t      len  = 0;
    utf8        base = do_name(cfg, cst->type(), len);
    snprintf(buf, sizeof(buf), "%.*s%s", int(len), base ? base : utf8(""), cfg.menu_help);
    return utf8(buf);
}


bool constant::do_collection_menu(constant::config_r cfg, menu_info &mi)
// ----------------------------------------------------------------------------
//   Build the collection menu for the given config
// ----------------------------------------------------------------------------
{
    uint      menuID        = 0;
    uint      infile        = 0;
    uint      inbuiltins    = 0;
    uint      menus         = cfg.last_menu - cfg.first_menu;
    size_t    maxb          = cfg.nbuiltins;
    auto      builtins      = cfg.builtins;
    unit_file cfile(cfg.file);

    // List all top-level menu entries in the file (up to 100)
    if (cfile.valid())
    {
        while (symbol_p mname = cfile.next(true))
        {
            if (!path_is_special(mname))
            {
                if (menuID++ >= menus)
                {
                    record(constants_error,
                           "Too many entries in file %s, %u > %u, %u top level",
                           cfg.file, menuID, menus, infile);
                    break;
                }
                if (path_top_level(mname))
                    infile++;
            }
        }
    }

    // A stock Constants file with retired categories still exists. Respect
    // the native built-in visibility setting rather than showing retired menus.
    bool show = cfg.show_builtins() || (!infile &&
                 (cfg.type != ID_constant || !menuID));
    // Count built-in top-level constant menu titles
    if (show)
    {
        for (size_t b = 0; b < maxb; b += 2)
        {
            if (!builtins[b + 1] || !*builtins[b + 1])
            {
                if (menuID++ >= menus)
                {
                    record(constants_error,
                           "Too many builtins after %s, %u > %u, "
                           "%u + %u top level",
                           cfg.file, menuID, menus, infile, inbuiltins);
                    break;
                }
                if (path_top_level(builtins[b]))
                    inbuiltins++;
            }
        }
        // If too many file entries, we may need to truncate builtins
        if (infile + inbuiltins > menus)
        {
            record(constants_error,
                   "Too many entries in file %s, %u + %u > %u, truncating",
                   cfg.file, infile, inbuiltins, menus);
            inbuiltins = menus - infile;
        }
    }

    uint mitems = infile + inbuiltins;
    menu::items_init(mi, mitems);
    menuID = 0;
    if (cfile.valid())
    {
        cfile.seek(0);
        while (symbol_p mname = cfile.next(true))
        {
            if (path_is_special(mname)) // Skip =Cycle menu and similar
                continue;
            if (menuID++ >= menus)
                break;
            if (!path_top_level(mname))
                continue;
            menu::items(mi, mname, id(cfg.first_menu + menuID - 1));
        }
    }
    if (show)
    {
        for (size_t b = 0; b < maxb; b += 2)
        {
            if (!builtins[b + 1] || !*builtins[b + 1])
            {
                if (menuID++ >= menus)
                    break;
                if (!path_top_level(builtins[b]))
                    continue;
                menu::items(mi, catalog_folder_label(cfg, builtins[b]), id(cfg.first_menu + menuID -1));
            }
        }
    }

    return true;
}



// ============================================================================
//
//   Constant-related commands
//
// ============================================================================

constant_p constant::do_key(config_r cfg, int key)
// ----------------------------------------------------------------------------
//   Return a softkey label as a constant value
// ----------------------------------------------------------------------------
{
    size_t   len = 0;
    if (utf8 txt = ui.label_for_function_key(key, &len))
        return do_lookup(cfg, txt, len, true);
    return nullptr;
}


object::result constant::lookup_command(config_r cfg, bool numerical)
// ----------------------------------------------------------------------------
//   Process a command that looks up in the given config (e.g. CONST)
// ----------------------------------------------------------------------------
{
    object_p name = rt.top();
    if (object_p sym = name->as_quoted(ID_object))
        name = sym;

    size_t len = 0;
    utf8   txt = nullptr;
    id     ty  = name->type();
    if (ty == ID_constant               ||
        ty == ID_standard_uncertainty   ||
        ty == ID_relative_uncertainty)
    {
        txt = constant_p(name)->name(&len);
    }
    else if (ty == ID_symbol || ty == ID_text)
    {
        txt = text_p(name)->value(&len);
    }
    else
    {
        rt.type_error();
        return ERROR;
    }

    if (!txt || !len)
    {
        cfg.error();
        return ERROR;
    }
    if (constant_p cst = constant::do_lookup(cfg, txt, len, false))
    {
        if (object_p value = cst->do_value(cfg))
        {
            if (numerical)
            {
                if (array_p a = value->as<array>())
                {
                    if (object_p item = a->at(cst->value_index()))
                        value = item;
                    else
                    {
                        cfg.error();
                        return ERROR;
                    }
                }
                else if (cst->value_index() != 0)
                {
                    cfg.error();
                    return ERROR;
                }

                if (expression_p expr = value->as<expression>())
                {
                    settings::SaveNumericalResults snr(true);
                    value = expr->evaluate();
                }
                else if (unit_p u = unit::get(value))
                {
                    if (algebraic_g expr = u->value()->as<expression>())
                    {
                        object_g gcvalue = value;
                        algebraic_g uexpr = u->uexpr();
                        if (algebraic::to_decimal(expr))
                            gcvalue = unit::simple(expr, uexpr);
                        value = gcvalue;
                    }
                }
            }
            if (rt.top(value))
                return OK;
        }
    }

    cfg.error();
    return ERROR;
}


object_p constant::lookup_menu(config_r cfg, utf8 name, size_t len)
// ----------------------------------------------------------------------------
//   Find the menu in the current configuratoin
// ----------------------------------------------------------------------------
{
    unit_file cfile(cfg.file);
    size_t    maxb     = cfg.nbuiltins;
    auto      builtins = cfg.builtins;
    uint      idx      = cfg.first_menu;

    // Check in-file constants
    if (cfile.valid())
    {
        cfile.seek(0);
        while (symbol_p category = cfile.next(true))
        {
            size_t clen = 0;
            utf8 ctxt = category->value(&clen);
            if (clen && len == clen && memcmp(name, ctxt, len) == 0)
                return object::static_object(id(idx));
            idx++;
        }
    }

    // Check built-in constants
    for (size_t b = 0; b < maxb; b += 2)
    {
        if (!builtins[b+1] || !*builtins[b+1])
        {
            cstring ctxt = builtins[b];
            if (ctxt[len] == 0 && memcmp(ctxt, name, len) == 0)
                return object::static_object(id(idx));
            idx++;
        }
    }

    return nullptr;
}


object_p constant::lookup_menu(config_r cfg, cstring name)
// ----------------------------------------------------------------------------
//   Find the menu in the current configuratoin
// ----------------------------------------------------------------------------
{
    return lookup_menu(cfg, utf8(name), strlen(name));
}


object_p constant::cache() const
// ----------------------------------------------------------------------------
//   Cache the constant value in the runtime
// ----------------------------------------------------------------------------
{
    constant_g cst   = this;

    // Clear constant cache if precision changed
    static uint precision = 0;
    if (Settings.Precision() != precision)
    {
        record(constants, "Precision changed from %u to %u",
               precision, Settings.Precision());
        rt.constants(0);
        precision = Settings.Precision();
    }

    uint       idx   = cst->index();
    object_g   value = rt.constant(idx);
    if (!value)
    {
        // Resize the cache if needed
        if (idx >= rt.constants())
            if (!rt.constants(idx+1))
                return nullptr;;

        save<bool> nodates(unit::nodates, true);
        value = cst->do_value(constants);
        rt.constant(idx, value);

        if (value)
            if (algebraic_g alg = value->as_extended_algebraic())
                if (to_decimal(alg, true))
                    value = +alg;
        if (!value)
        {
            if (!rt.error())
                rt.invalid_constant_error();
            return nullptr;
        }
        rt.constant(idx, value);
        cleaner::disable();
    }
    return value;
}


object_p constant::uncache() const
// ----------------------------------------------------------------------------
//   Remove the cached value from the runtime
// ----------------------------------------------------------------------------
{
    constant_g cst   = this;
    uint       idx   = cst->index();
    if (idx < rt.constants())
        rt.constant(idx, nullptr);
    return +cst;
}



// ============================================================================
//
//   Standard and relative uncertainty
//
// ============================================================================

const constant::config standard_uncertainty::standard =
// ----------------------------------------------------------------------------
//  Define the configuration for the standard uncertainty of constants
// ----------------------------------------------------------------------------
{
    .menu_help      = " Constants",
    .help           = " Constant",
    .prefix         = U'Ⓢ',
    .type           = ID_standard_uncertainty,
    .first_menu     = ID_ConstantsMenu00,
    .last_menu      = ID_ConstantsMenu99,
    .name           = ID_constant_menu_name,
    .value          = ID_constant_menu_value,
    .command        = ID_constant_menu_range,
    .file           = "config/constants.csv",
    .library        = "library",
    .builtins       = basic_constants,
    .nbuiltins      = sizeof(basic_constants) / sizeof(*basic_constants),
    .vlabel         = "StdUnc",
    .clabel         = nullptr,
    .error          = invalid_constant_error,
    .show_builtins  = show_builtin_constants,
    .stack_prefix   = true,
    .ignore_case    = false,
};


SIZE_BODY(standard_uncertainty)
// ----------------------------------------------------------------------------
//   Compute the size
// ----------------------------------------------------------------------------
{
    object_p p = object_p(payload(o));
    p += leb128size(p);
    return byte_p(p) - byte_p(o);
}


PARSE_BODY(standard_uncertainty)
// ----------------------------------------------------------------------------
//    Skip, the actual parsing is done in the symbol parser
// ----------------------------------------------------------------------------
{
    return do_parsing(standard, p);
}


RENDER_BODY(standard_uncertainty)
// ----------------------------------------------------------------------------
//   Render the constant into the given constant buffer
// ----------------------------------------------------------------------------
{
    return do_rendering(standard, o, r);
}


const constant::config relative_uncertainty::relative =
// ----------------------------------------------------------------------------
//  Define the configuration for the relative uncertainty of constants
// ----------------------------------------------------------------------------
{
    .menu_help      = " Constants",
    .help           = " Constant",
    .prefix         = U'Ⓡ',
    .type           = ID_relative_uncertainty,
    .first_menu     = ID_ConstantsMenu00,
    .last_menu      = ID_ConstantsMenu99,
    .name           = ID_constant_menu_name,
    .value          = ID_constant_menu_value,
    .command        = ID_object,
    .file           = "config/constants.csv",
    .library        = "library",
    .builtins       = basic_constants,
    .nbuiltins      = sizeof(basic_constants) / sizeof(*basic_constants),
    .vlabel         = "RelUnc",
    .clabel         = nullptr,
    .error          = invalid_constant_error,
    .show_builtins  = show_builtin_constants,
    .stack_prefix   = true,
    .ignore_case    = false,
};


SIZE_BODY(relative_uncertainty)
// ----------------------------------------------------------------------------
//   Compute the size
// ----------------------------------------------------------------------------
{
    object_p p = object_p(payload(o));
    p += leb128size(p);
    return byte_p(p) - byte_p(o);
}


PARSE_BODY(relative_uncertainty)
// ----------------------------------------------------------------------------
//    Skip, the actual parsing is done in the symbol parser
// ----------------------------------------------------------------------------
{
    return do_parsing(relative, p);
}


RENDER_BODY(relative_uncertainty)
// ----------------------------------------------------------------------------
//   Render the constant into the given constant buffer
// ----------------------------------------------------------------------------
{
    return do_rendering(relative, o, r);
}
