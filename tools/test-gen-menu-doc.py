#!/usr/bin/env python3
# OS84 regression checks for the inherited DB48X menu documentation tool.
# Run on a host, not on the calculator. The C++ fixture extracts the original
# menu bodies and pagination functions; it mocks hardware, labels and settings.
import importlib.util
import pathlib
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
spec = importlib.util.spec_from_file_location('gen_menu_doc', ROOT/'tools/gen-menu-doc.py')
gen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen)


def extract_function(source, signature):
    start = source.index(signature)
    brace = source.index('{', start)
    depth = 1
    for end in range(brace+1, len(source)):
        depth += (source[end] == '{') - (source[end] == '}')
        if not depth:
            return source[start:end+1]
    raise AssertionError(signature)


def compile_menu_fixture(tmp, color):
    source = (ROOT/'src/menu.cc').read_text()
    bodies = source[source.index('MENU(MainMenu,'):]
    names = re.findall(r'^MENU(?:_BODY)?\((\w+)[,)]', bodies, re.M)
    macro_start = source.index('#define MENU(SysMenu,')
    macro_end = source.index('\n\n', macro_start)
    macro = source[macro_start:macro_end]
    runtime = '\n'.join(extract_function(source, sig) for sig in (
        'void menu::items_init(info &mi, uint nitems, uint planes, uint vplanes)',
        'void menu::items(info &mi, id action)',
        'void menu::items(info &mi, cstring label, object_p action)'))
    ids = sorted(set(re.findall(r'\bID_\w+', bodies+runtime)))
    label_types = sorted(set(re.findall(r'\b(\w+)::label', bodies)))
    cpp = '''#include <array>
#include <iostream>
#include <string>
#include <vector>
#include <cstdlib>
using uint=unsigned; using unicode=char32_t; using cstring=const char*;
constexpr bool OK=true;
'''
    cpp += 'enum id { '+','.join(ids)+', ID_COUNT };\n'
    cpp += 'const char* names[]={'+','.join('"'+x[3:]+'"' for x in ids)+'};\n'
    cpp += '''struct Obj { id value; const char* fancy() const {return names[value];}
    unicode marker() const {return 0;} };
using object_p=const Obj*;
struct command { static object_p static_object(id i) {
    static std::array<Obj,ID_COUNT> objects{};
    objects[i].value=i; return &objects[i]; } };
struct Info { uint page=0, planes=0, plane=0,index=0,marker=0,skip=0,pages=0; };
struct Slot { std::string label; std::string action; };
struct UI { static constexpr uint NUM_SOFTKEYS=6; uint npages=0;
    std::array<Slot,18> slots;
    void menus(uint,cstring,object_p) {slots={};}
    void pages(uint n) {npages=n;}
    void menu(uint i,cstring label,object_p action) {slots.at(i)={label?label:"",action?names[action->value]:""};}
    void marker(uint,unicode,bool) {}
    uint shift_plane() {return 0;}
} ui;
struct SettingsType { bool decimal=false; id MenuAppearance(){return ID_COUNT;}
    bool DecimalComma(){return decimal;} } Settings;
struct menu { using info=Info; using menu_label_fn=cstring(*)(id);
    static void items_init(info&,uint,uint,uint);
    static void items_init(info& m,uint n,uint p=3){items_init(m,n,p,p);}
    static void items(info&){}
    static void items(info&,id);
    static void items(info&,cstring,object_p);
    static void items(info& m,cstring l,id i){items(m,l,command::static_object(i));}
    template<class... A> static void items(info& m,cstring l,id i,A... a){items(m,l,i);items(m,a...);}
    template<class... A> static void items(info& m,id i,A... a){items(m,i);items(m,a...);}
    template<class... A> static void items(info& m,menu_label_fn l,id i,A... a){items(m,l(i),i);items(m,a...);}
    static uint count(){return 0;}
    template<class... A> static uint count(id,A... a){return 1+count(a...);}
    template<class... A> static uint count(cstring,id,A... a){return 1+count(a...);}
    template<class... A> static uint count(menu_label_fn,id,A... a){return 1+count(a...);}
};
'''
    cpp += runtime+'\n'
    for name in label_types:
        cpp += 'struct '+name+' { static cstring label(id) {return "['+name+']";} };\n'
    cpp += 'struct Bodies:menu {\n'+''.join('static bool '+n+'(info&);\n' for n in names)+'};\n'
    cpp += '#define MENU_BODY(name) bool Bodies::name(info &mi)\n'+macro+'\n'+bodies
    cpp += '''\nvoid dump(const char* name,bool (*fn)(Info&)) {
    uint pages=1;
    for(uint p=0;p<pages;p++) {Info m; m.page=p; fn(m); pages=ui.npages;
        for(uint i=0;i<18;i++) {const auto &s=ui.slots[i];
            std::cout<<name<<"\\t"<<p<<"\\t"<<i<<"\\t"<<s.action<<"\\t"<<s.label<<"\\n";}}
}\nint main(int argc,char** argv){Settings.decimal=argc>1 && argv[1][0]=='1';\n'''
    cpp += ''.join('dump("'+n+'",Bodies::'+n+');\n' for n in names)+'}\n'
    path = tmp/'menu-fixture.cc'; path.write_text(cpp)
    exe = tmp/'menu-fixture'
    cmd = ['c++','-std=c++17','-O0',str(path),'-o',str(exe)]
    if color: cmd.insert(1,'-DCONFIG_COLOR=1')
    subprocess.run(cmd,check=True)
    return exe


class TestGenerator(unittest.TestCase):
    def test_all_native_menu_positions_fixture(self):
        # Four extracted-source fixture runs: mono/color x both decimal states.
        for color in (False,True):
            menus=gen.parse_menu_cc(gen.MENU_CC,color=color)
            gen.check_menu_coverage(gen.MENU_CC.parent,menus)
            with tempfile.TemporaryDirectory() as path:
                exe=compile_menu_fixture(pathlib.Path(path),color)
                for decimal in (False,True):
                    raw=subprocess.check_output([str(exe),str(int(decimal))],text=True)
                    seen=set()
                    for line in raw.splitlines():
                        name,page,slot,action,label=line.split('\t',4)
                        p,i=int(page),int(slot)
                        seen.add((name,p,i))
                        entries=menus[name]; cols=5 if len(entries)>18 else 6
                        expected_label,expected_id='', ''
                        row,col=divmod(i,6)
                        if cols==5 and col==5:
                            expected_id={0:'MenuNextPage',1:'MenuPreviousPage'}.get(row,'')
                        else:
                            index=p*cols*3+row*cols+col
                            if index<len(entries):
                                expected_label,expected_id=entries[index]
                        self.assertEqual(action,expected_id,(name,p,i))
                        if expected_label is not None and not (cols==5 and col==5):
                            # Upstream extract_c_string strips cursor hints.
                            actual=label.replace('\t','').replace('\n',' ')
                            if ' / ' in expected_label and name=='SeparatorModesMenu':
                                expected_label=expected_label.split(' / ')[0 if decimal else 1]
                            self.assertEqual(actual,expected_label,(name,p,i))
                    expected=sum(18*((len(v)+14)//15 if len(v)>18 else 1) for v in menus.values())
                    self.assertEqual(len(seen),expected)
                    print(f'PASS extracted C++ menu/pagination: color={color} decimal={decimal}, {len(menus)} menus, {expected} slots')

    def test_known_regressions(self):
        menus=gen.parse_menu_cc(gen.MENU_CC)
        ui=menus['UserInterfaceModesMenu']
        self.assertEqual(len(ui),48)
        self.assertEqual(ui[45:],[('',''),('',''),('Static','StaticMenuLabels')])
        self.assertEqual(len(menus['StatisticsMenu']),45)
        names=gen.parse_ids_tbl(gen.IDS_TBL)
        docs=gen.build_doc_index(gen.DOC_CMDS,'dm32')
        for label,ident,expected in [('Min','MinData','#minΣ'),('Max','MaxData','#maxΣ'),('Equation','RegressionFormula','#regressionformula'),('IfThen','IfThen','#if'),('IfElse','IfThenElse','#if'),('Circle','Circle','#graphics-circle-operation'),('Ellipse','Ellipse','#graphics-ellipse-operation'),('Rect','Rect','#graphics-rectangle-operation'),('Draw','DrawRetained','#drawretained')]:
            self.assertEqual(gen.resolve(label,ident,names,docs,set(menus))[1],expected)
        self.assertNotIn('ToPixmap',[i for _,i in menus['GraphicsMenu']])
        self.assertIn('ToPixmap',[i for _,i in gen.parse_menu_cc(gen.MENU_CC,color=True)['GraphicsMenu']])

    def test_fail_closed_and_literals(self):
        for body in ['"abc", unknown', 'unknown, ID_X', '"abc"']:
            with self.assertRaises(ValueError): gen.parse_menu_items(body)
        with self.assertRaises(ValueError):
            gen.parse_linear_body('items_init(mi,2);items(mi,ID_X);return OK;', 'bad')
        with self.assertRaises(ValueError):
            gen.parse_linear_body('items_init(mi,1);if(true)items(mi,ID_X);return OK;', 'bad')
        self.assertEqual(gen.strip_c_comments('"//" // comment\n"/*x*/"'),'"//"  \n"/*x*/"')
        self.assertEqual(gen.native_anchor('MinΣ'),'minΣ')
        self.assertIsNone(gen.native_anchor('X (Y)'))
        self.assertIsNone(gen.native_anchor('x'*59))

    def test_dm32_native_access_labels(self):
        labels = gen.native_key_labels(gen.UI_CC)
        direct = gen.parse_keymap(gen.UI_CC)
        self.assertEqual(labels['KEY_SIGMA'], '⚙ (A)')
        self.assertEqual(labels['KEY_SQRT'], '√x (C)')
        self.assertEqual(labels['KEY_LN'], 'MTH (E)')
        self.assertEqual(labels['KEY_RCL'], 'VAR (H)')
        self.assertEqual(labels['KEY_RDN'], 'STK (I)')
        self.assertEqual(direct['MainMenu'], [(2, 'KEY_SIGMA')])
        self.assertEqual(direct['UserInterfaceModesMenu'], [(2, 'KEY_CHS')])
        menus = gen.parse_menu_cc(gen.MENU_CC)
        for ident in set(menus) | gen.EXTERNAL_MENUS:
            for plane, key in direct.get(ident, []):
                self.assertIn(key, labels)
        parents = gen.build_parents(menus)
        self.assertIn('🟦 ⚙ (A)', gen.format_access_line('MainMenu', direct, parents, menus, labels, native_labels=True))
        self.assertIn('🟦 +/- (N)', gen.format_access_line('UserInterfaceModesMenu', direct, parents, menus, labels, native_labels=True))

    def test_regeneration(self):
        for model in ('dm32','dm42'):
            subprocess.run([sys.executable,str(gen.ROOT/'tools/gen-menu-doc.py'),'--model',model,'--check'],check=True)


if __name__=='__main__': unittest.main(verbosity=2)
