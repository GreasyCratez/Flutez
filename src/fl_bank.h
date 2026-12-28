// Written by tools/bank.py: do not edit.
#pragma once
#include "fl_params.h"
namespace fl {
struct PVal { int id; float value; };
struct Program { const char* name; const PVal* values; int count; };
static const PVal kProg0[] = {{kvoices, 1.0f}, {kvolume, -1.3f}};
static const PVal kProg1[] = {{kbreath, 74.0f}, {kwind, 18.0f}, {kchiff, 26.0f}, {kvib, 32.0f}, {kvrate, 5.4f}, {kvdelay, 280.0f}, {krmix, 42.0f}, {krsize, 72.0f}, {kair, 48.0f}, {kvoices, 1.0f}, {kvolume, -2.7f}};
static const PVal kProg2[] = {{ksize, -72.0f}, {ktrans, 12.0f}, {kbright, 74.0f}, {kchiff, 46.0f}, {kwind, 14.0f}, {kvib, 22.0f}, {kvrate, 5.8f}, {krmix, 28.0f}, {kvoices, 1.0f}, {kvolume, -1.8f}};
static const PVal kProg3[] = {{kgrowl, 42.0f}, {kbreath, 84.0f}, {kchiff, 48.0f}, {kwind, 34.0f}, {kvib, 18.0f}, {kscoop, -22.0f}, {kdrive, 14.0f}, {ksqueeze, 24.0f}, {krmix, 18.0f}, {kvoices, 1.0f}, {kvolume, -3.5f}};
static const PVal kProg4[] = {{kroll, 78.0f}, {kbreath, 82.0f}, {ktongue, 64.0f}, {kchiff, 44.0f}, {kbright, 64.0f}, {kvib, 0.0f}, {krmix, 22.0f}, {kvoices, 1.0f}, {kvolume, -3.8f}};
static const PVal kProg5[] = {{kplayers, 2.0f}, {kapart, 58.0f}, {kdetune, 9.0f}, {kbreath, 66.0f}, {kwind, 20.0f}, {katk, 44.0f}, {kvib, 20.0f}, {krmix, 40.0f}, {krsize, 68.0f}, {kvolume, -5.9f}};
static const PVal kProg6[] = {{kflute, 1.0f}, {ktrans, -5.0f}, {kbreath, 68.0f}, {kwind, 30.0f}, {kchiff, 24.0f}, {kvib, 28.0f}, {kvrate, 4.8f}, {kvdelay, 340.0f}, {krmix, 34.0f}, {krsize, 62.0f}, {kvoices, 1.0f}, {kvolume, -0.6f}};
static const PVal kProg7[] = {{kflute, 1.0f}, {ktrans, -12.0f}, {ksize, 34.0f}, {ksubtone, 36.0f}, {kwind, 42.0f}, {katk, 65.0f}, {krel, 320.0f}, {kvib, 22.0f}, {krmix, 48.0f}, {krsize, 76.0f}, {kair, 46.0f}, {kvoices, 1.0f}, {kvolume, 0.6f}};
static const PVal kProg8[] = {{kflute, 1.0f}, {kplayers, 1.0f}, {kapart, 44.0f}, {kdetune, 7.0f}, {kbreath, 62.0f}, {kwind, 26.0f}, {katk, 90.0f}, {krel, 420.0f}, {kvib, 20.0f}, {krmix, 46.0f}, {krsize, 74.0f}, {kvolume, -4.5f}};
static const PVal kProg9[] = {{kflute, 1.0f}, {ktrans, -12.0f}, {ksize, 82.0f}, {kbright, 38.0f}, {kbreath, 70.0f}, {kwind, 34.0f}, {kkeynoise, 38.0f}, {kvib, 14.0f}, {krmix, 30.0f}, {kvoices, 1.0f}, {kvolume, 0.7f}};
static const PVal kProg10[] = {{kflute, 2.0f}, {kbreath, 74.0f}, {kwind, 28.0f}, {kchiff, 48.0f}, {kpanbleed, 44.0f}, {kvib, 24.0f}, {krmix, 38.0f}, {krsize, 66.0f}, {kvoices, 1.0f}, {kvolume, -2.9f}};
static const PVal kProg11[] = {{kflute, 2.0f}, {korn, 6.0f}, {kornamt, 64.0f}, {kornspeed, 62.0f}, {kornprob, 72.0f}, {kchiff, 58.0f}, {kpanbleed, 56.0f}, {krmix, 44.0f}, {krsize, 74.0f}, {kemix, 22.0f}, {ketime, 5.0f}, {kvoices, 1.0f}, {kvolume, -3.0f}};
static const PVal kProg12[] = {{kflute, 2.0f}, {kbreath, 66.0f}, {kwind, 38.0f}, {kchiff, 44.0f}, {kpanbleed, 48.0f}, {katk, 34.0f}, {krel, 280.0f}, {kemix, 46.0f}, {ketime, 5.0f}, {kefb, 48.0f}, {krmix, 52.0f}, {krsize, 82.0f}, {kvolume, -4.1f}};
static const PVal kProg13[] = {{kflute, 2.0f}, {kplayers, 3.0f}, {kapart, 68.0f}, {kdetune, 11.0f}, {kbreath, 60.0f}, {katk, 220.0f}, {krel, 760.0f}, {kvib, 16.0f}, {kcmix, 24.0f}, {krmix, 50.0f}, {krsize, 80.0f}, {kvolume, -7.8f}};
static const PVal kProg14[] = {{kflute, 2.0f}, {ktrans, -12.0f}, {ksize, 56.0f}, {kbreath, 72.0f}, {kwind, 44.0f}, {kchiff, 52.0f}, {kpanbleed, 60.0f}, {krmix, 40.0f}, {krsize, 70.0f}, {kvoices, 1.0f}, {kvolume, -2.5f}};
static const PVal kProg15[] = {{kflute, 3.0f}, {kbreath, 68.0f}, {kwind, 34.0f}, {kchiff, 40.0f}, {kmuraiki, 58.0f}, {kmeridepth, 74.0f}, {kvib, 26.0f}, {kvstyle, 1.0f}, {katk, 42.0f}, {krmix, 42.0f}, {krsize, 72.0f}, {kvoices, 1.0f}, {kvolume, -1.3f}};
static const PVal kProg16[] = {{kflute, 3.0f}, {kangle, -46.0f}, {kmeridepth, 82.0f}, {ksubtone, 28.0f}, {kwind, 46.0f}, {kmuraiki, 52.0f}, {korn, 5.0f}, {kornamt, 58.0f}, {katk, 55.0f}, {krel, 340.0f}, {krmix, 48.0f}, {krsize, 78.0f}, {kvoices, 1.0f}, {kvolume, -0.9f}};
static const PVal kProg17[] = {{kflute, 3.0f}, {kbreath, 78.0f}, {kmuraiki, 88.0f}, {kchiff, 64.0f}, {kwind, 52.0f}, {kover, 26.0f}, {korn, 5.0f}, {kornamt, 72.0f}, {kornspeed, 58.0f}, {kemix, 26.0f}, {ketime, 6.0f}, {krmix, 58.0f}, {krsize, 88.0f}, {kvoices, 1.0f}, {kvolume, -3.6f}};
static const PVal kProg18[] = {{kflute, 3.0f}, {ktrans, -12.0f}, {ksize, 48.0f}, {kbreath, 66.0f}, {kwind, 44.0f}, {kmuraiki, 66.0f}, {kmeridepth, 70.0f}, {krmix, 44.0f}, {krsize, 76.0f}, {kvoices, 1.0f}, {kvolume, -0.5f}};
static const PVal kProg19[] = {{kflute, 3.0f}, {kbreath, 44.0f}, {ksubtone, 72.0f}, {kwind, 82.0f}, {kleak, 62.0f}, {kmuraiki, 80.0f}, {katk, 120.0f}, {krel, 480.0f}, {krmix, 50.0f}, {krsize, 80.0f}, {kvolume, 5.4f}};
static const PVal kProg20[] = {{kflute, 4.0f}, {kbreath, 70.0f}, {kwind, 20.0f}, {kchiff, 22.0f}, {kglide, 110.0f}, {korn, 4.0f}, {kornamt, 48.0f}, {kornspeed, 42.0f}, {kvib, 24.0f}, {krmix, 38.0f}, {krsize, 66.0f}, {kvoices, 1.0f}, {kvolume, -2.0f}};
static const PVal kProg21[] = {{kflute, 4.0f}, {ktrans, -5.0f}, {ksize, 28.0f}, {kbreath, 64.0f}, {kwind, 24.0f}, {kglide, 150.0f}, {korn, 4.0f}, {kornamt, 66.0f}, {kornspeed, 34.0f}, {kvib, 32.0f}, {kvrate, 4.6f}, {krmix, 46.0f}, {krsize, 76.0f}, {kvoices, 1.0f}, {kvolume, -1.1f}};
static const PVal kProg22[] = {{kflute, 4.0f}, {kbreath, 66.0f}, {kwind, 16.0f}, {kbright, 44.0f}, {katk, 52.0f}, {krel, 260.0f}, {kplayers, 1.0f}, {kapart, 36.0f}, {kdetune, 6.0f}, {krmix, 42.0f}, {krsize, 70.0f}, {kvolume, -5.0f}};
static const PVal kProg23[] = {{kflute, 4.0f}, {kbreath, 72.0f}, {kglide, 220.0f}, {kscoop, -38.0f}, {korn, 4.0f}, {kornamt, 72.0f}, {kornspeed, 28.0f}, {kemix, 28.0f}, {ketime, 4.0f}, {kefb, 40.0f}, {krmix, 50.0f}, {krsize, 82.0f}, {kvoices, 1.0f}, {kvolume, -3.4f}};
static const PVal kProg24[] = {{kflute, 5.0f}, {kbreath, 70.0f}, {kwind, 42.0f}, {kchiff, 46.0f}, {kmuraiki, 56.0f}, {kmeridepth, 72.0f}, {kvib, 28.0f}, {kvstyle, 2.0f}, {krmix, 44.0f}, {krsize, 74.0f}, {kvoices, 1.0f}, {kvolume, -1.8f}};
static const PVal kProg25[] = {{kflute, 5.0f}, {ktrans, -5.0f}, {kbreath, 54.0f}, {ksubtone, 44.0f}, {kwind, 62.0f}, {kleak, 36.0f}, {katk, 74.0f}, {krel, 320.0f}, {krmix, 52.0f}, {krsize, 82.0f}, {kvoices, 1.0f}, {kvolume, 2.2f}};
static const PVal kProg26[] = {{kflute, 5.0f}, {kbreath, 84.0f}, {kover, 52.0f}, {kangle, 26.0f}, {kwind, 48.0f}, {kmuraiki, 64.0f}, {kvib, 34.0f}, {kvstyle, 2.0f}, {kvrate, 6.0f}, {krmix, 36.0f}, {kvoices, 1.0f}, {kvolume, 1.6f}};
static const PVal kProg27[] = {{kflute, 5.0f}, {kplayers, 1.0f}, {kapart, 50.0f}, {kdetune, 12.0f}, {kbreath, 66.0f}, {kwind, 48.0f}, {kscoop, -28.0f}, {kemix, 34.0f}, {ketime, 3.0f}, {kefb, 44.0f}, {krmix, 48.0f}, {krsize, 78.0f}, {kvolume, -4.4f}};
static const PVal kProg28[] = {{kflute, 6.0f}, {kbreath, 76.0f}, {kchiff, 64.0f}, {kwind, 16.0f}, {korn, 1.0f}, {kornamt, 52.0f}, {kornspeed, 72.0f}, {kornprob, 74.0f}, {kvib, 18.0f}, {krmix, 26.0f}, {krsize, 50.0f}, {kvoices, 1.0f}, {kvolume, -2.1f}};
static const PVal kProg29[] = {{kflute, 6.0f}, {kbreath, 78.0f}, {kchiff, 68.0f}, {korn, 3.0f}, {kornamt, 58.0f}, {kornspeed, 68.0f}, {kornprob, 78.0f}, {kvib, 22.0f}, {kvrate, 5.8f}, {krmix, 30.0f}, {krsize, 54.0f}, {kvoices, 1.0f}, {kvolume, -2.3f}};
static const PVal kProg30[] = {{kflute, 6.0f}, {ktrans, -12.0f}, {ksize, 62.0f}, {kbright, 48.0f}, {kbreath, 72.0f}, {kchiff, 52.0f}, {kwind, 28.0f}, {korn, 2.0f}, {kornamt, 46.0f}, {kornspeed, 54.0f}, {krmix, 40.0f}, {krsize, 68.0f}, {kvoices, 1.0f}, {kvolume, -1.7f}};
static const PVal kProg31[] = {{kflute, 6.0f}, {ktrans, 12.0f}, {ksize, -30.0f}, {kbreath, 80.0f}, {kchiff, 72.0f}, {ktongue, 70.0f}, {korn, 1.0f}, {kornamt, 48.0f}, {kornspeed, 84.0f}, {kvib, 12.0f}, {krmix, 24.0f}, {kvoices, 1.0f}, {kvolume, -2.6f}};
static const PVal kProg32[] = {{kflute, 0.0f}, {kstop, 92.0f}, {kfocus, 20.0f}, {kwind, 26.0f}, {kchiff, 42.0f}, {kpanbleed, 24.0f}, {krmix, 38.0f}, {krsize, 66.0f}, {kvolume, -2.3f}};
static const PVal kProg33[] = {{kflute, 3.0f}, {kmaterial, 6.0f}, {kbright, 72.0f}, {kover, 24.0f}, {kwind, 30.0f}, {kcmix, 32.0f}, {kemix, 28.0f}, {ketime, 5.0f}, {krmix, 56.0f}, {krsize, 86.0f}, {kvolume, -5.4f}};
static const PVal kProg34[] = {{kflute, 2.0f}, {kmaterial, 4.0f}, {kplayers, 3.0f}, {kapart, 76.0f}, {kdetune, 8.0f}, {kbreath, 68.0f}, {katk, 160.0f}, {krel, 620.0f}, {krmix, 58.0f}, {krsize, 86.0f}, {kvolume, -9.6f}};
static const PVal kProg35[] = {{kflute, 1.0f}, {klofi, 64.0f}, {kwow, 52.0f}, {kdust, 44.0f}, {khiss, 28.0f}, {khcut, 4200.0f}, {kbits, 28.0f}, {ksrate, 24.0f}, {kwind, 32.0f}, {krmix, 24.0f}, {kvolume, -4.3f}};
static const PVal kProg36[] = {{kflute, 4.0f}, {klofi, 54.0f}, {kwow, 64.0f}, {kflutter, 42.0f}, {ktape, 52.0f}, {kdrops, 24.0f}, {khcut, 4600.0f}, {kemix, 32.0f}, {ketime, 8.0f}, {kefb, 44.0f}, {krmix, 38.0f}, {kvolume, -4.8f}};
static const PVal kProg37[] = {{kflute, 6.0f}, {kemix, 62.0f}, {ketime, 3.0f}, {kefb, 64.0f}, {ketone, 32.0f}, {kdec, 220.0f}, {ksus, 40.0f}, {ktongue, 70.0f}, {krmix, 34.0f}, {kvib, 0.0f}, {kvolume, 1.7f}};
static const PVal kProg38[] = {{kflute, 0.0f}, {kplayers, 3.0f}, {kapart, 82.0f}, {kdetune, 11.0f}, {katk, 420.0f}, {krel, 1100.0f}, {kbreath, 56.0f}, {kwind, 32.0f}, {kcmix, 42.0f}, {kctype, 1.0f}, {krmix, 62.0f}, {krsize, 88.0f}, {kair, 64.0f}, {kvolume, -5.4f}};
static const PVal kProg39[] = {{kflute, 5.0f}, {kpmix, 78.0f}, {kprate, 0.22f}, {kpdepth, 72.0f}, {kpfb, 44.0f}, {kwind, 42.0f}, {krmix, 44.0f}, {krsize, 74.0f}, {kvoices, 1.0f}, {kvolume, 0.9f}};
static const PVal kProg40[] = {{kflute, 0.0f}, {kmaterial, 6.0f}, {kover, 74.0f}, {kbreath, 82.0f}, {kwind, 24.0f}, {kcrook, 24.0f}, {kemix, 34.0f}, {ketime, 4.0f}, {kefb, 48.0f}, {krmix, 60.0f}, {krsize, 90.0f}, {kvolume, -5.2f}};
static const PVal kProg41[] = {{kflute, 1.0f}, {kamp, 4.0f}, {kdrive, 24.0f}, {klofi, 46.0f}, {kmono, 95.0f}, {khum, 18.0f}, {khiss, 30.0f}, {kdust, 26.0f}, {kvib, 34.0f}, {krmix, 18.0f}, {kvolume, -3.9f}};
static const PVal kProg42[] = {{korn, 7.0f}, {kornamt, 50.0f}, {kornspeed, 62.0f}, {kornprob, 30.0f}, {kbreath, 72.0f}, {kchiff, 22.0f}, {kwind, 16.0f}, {kvib, 12.0f}, {krmix, 36.0f}, {krsize, 64.0f}, {kvoices, 1.0f}, {kvolume, -0.9f}};
static const PVal kProg43[] = {{kflute, 6.0f}, {korn, 7.0f}, {kornamt, 50.0f}, {kornspeed, 74.0f}, {kornprob, 30.0f}, {kbreath, 74.0f}, {kchiff, 56.0f}, {kvib, 8.0f}, {krmix, 28.0f}, {kvoices, 1.0f}, {kvolume, -1.3f}};
static const Program factoryBank[] = {
  {"Silver Concert", kProg0, 2},
  {"Recital Hall", kProg1, 11},
  {"Piccolo Bright", kProg2, 10},
  {"Jazz Sing Flute", kProg3, 11},
  {"Flutter Lead", kProg4, 9},
  {"Woodwind Trio", kProg5, 10},
  {"Velvet Alto", kProg6, 12},
  {"Low Mist Alto", kProg7, 13},
  {"Nocturne Chamber", kProg8, 12},
  {"Bass Silver", kProg9, 11},
  {"Andean Pan", kProg10, 10},
  {"Mountain Brush", kProg11, 13},
  {"Canyon Echoes", kProg12, 13},
  {"Hollow Choir", kProg13, 12},
  {"Low Zampona", kProg14, 11},
  {"Bamboo Honkyoku", kProg15, 13},
  {"Meri Lament", kProg16, 14},
  {"Temple Wind", kProg17, 15},
  {"Deep Root Cane", kProg18, 11},
  {"Breath Only", kProg19, 11},
  {"Dawn Bansuri", kProg20, 13},
  {"Evening Raga", kProg21, 15},
  {"Silk Bamboo", kProg22, 12},
  {"Monsoon Glide", kProg23, 14},
  {"Desert Ney", kProg24, 12},
  {"Whisper Dem", kProg25, 12},
  {"Searing Overblow", kProg26, 12},
  {"Caravan Dusk", kProg27, 13},
  {"Irish Penny", kProg28, 13},
  {"Session Roll", kProg29, 13},
  {"Low Whistle", kProg30, 14},
  {"High Jig", kProg31, 13},
  {"Stopped Silver", kProg32, 9},
  {"Glass Shakuhachi", kProg33, 11},
  {"Bamboo Pipe Organ", kProg34, 11},
  {"Dusty Crate Flute", kProg35, 11},
  {"Tape Melody", kProg36, 12},
  {"Dub Whistle", kProg37, 11},
  {"Cloud Ensemble", kProg38, 14},
  {"Phased Ney", kProg39, 10},
  {"Overblown Crystal", kProg40, 12},
  {"Vintage Radio Flute", kProg41, 11},
  {"Court Trill", kProg42, 12},
  {"Whistle Trill", kProg43, 11},
};
constexpr int kNumPrograms = 44;
}  // namespace fl
