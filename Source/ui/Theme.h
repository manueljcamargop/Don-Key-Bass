#pragma once

#include <juce_graphics/juce_graphics.h>

namespace dkb::theme
{

namespace col
{
    // Paleta inspirada en el diseño base F-BASS 5 VST3 (madera de estudio + chasis carbón + ámbar cálido)
    inline const juce::Colour windowBg      { 0xff141416 };
    inline const juce::Colour headerBg      { 0xff1a1a1d };
    inline const juce::Colour deckBg        { 0xff1e1e21 };
    inline const juce::Colour panelBg       { 0xff242428 };
    inline const juce::Colour panelInset    { 0xff161618 };
    inline const juce::Colour panelBorder   { 0xff34343a };
    inline const juce::Colour divider       { 0xff101012 };

    // Madera cálida de estudio (marco superior del bajo)
    inline const juce::Colour woodLight     { 0xff9a6437 };
    inline const juce::Colour woodMid       { 0xff754623 };
    inline const juce::Colour woodDark      { 0xff492711 };
    inline const juce::Colour woodFrame     { 0xff351c0c };

    // Acento Ámbar / Naranja Hardware (arcos de perillas, LEDs, cursores activos)
    inline const juce::Colour amber         { 0xfff29339 };
    inline const juce::Colour amberBright   { 0xffffbc66 };
    inline const juce::Colour amberGlow     { 0x66ff9933 };
    inline const juce::Colour amberDim      { 0xff7a4618 };

    // Texto
    inline const juce::Colour textStrong    { 0xfff0eee9 };
    inline const juce::Colour text          { 0xffc8c4bc };
    inline const juce::Colour textDim       { 0xff807c75 };

    // Controles
    inline const juce::Colour controlBg     { 0xff2d2d32 };
    inline const juce::Colour controlHover  { 0xff393940 };
    inline const juce::Colour knobCap       { 0xff1d1d20 };
    inline const juce::Colour knobSkirt     { 0xff2b2b30 };
    inline const juce::Colour knobTrack     { 0xff34343a };

    // Medidor
    inline const juce::Colour meterGood     { 0xff52c45a };
    inline const juce::Colour meterWarn     { 0xfff29339 };
    inline const juce::Colour meterClip     { 0xffe04848 };

    // Fender 3-Tone Sunburst & Hardware
    inline const juce::Colour burstCenter   { 0xffd28d38 };
    inline const juce::Colour burstMid      { 0xff8d3a14 };
    inline const juce::Colour burstEdge     { 0xff180a06 };
    inline const juce::Colour tortoiseDark  { 0xff46130d };
    inline const juce::Colour tortoiseLight { 0xff8c311a };
    inline const juce::Colour rosewood      { 0xff3b2116 };
    inline const juce::Colour maple         { 0xffe4c28e };
    inline const juce::Colour chromeLight   { 0xffe5e7eb };
    inline const juce::Colour chromeMid     { 0xff9fa4ad };
    inline const juce::Colour chromeDark    { 0xff494d54 };
} // namespace col

inline juce::Font makeFont (float height, bool bold = false)
{
    auto opts = juce::FontOptions (height);
    if (bold)
        opts = opts.withStyle ("Bold");
    return juce::Font (opts);
}

} // namespace dkb::theme
