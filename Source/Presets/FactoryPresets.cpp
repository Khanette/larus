#include "FactoryPresets.h"
#include "PresetBankPart1.h"
#include "PresetBankPart2.h"
#include "PresetBankPart3.h"
#include "PresetBankPart4.h"
#include "../DSP/Parameters.h"

namespace larus
{

const std::vector<PresetData>& FactoryPresets::getAll()
{
    static const std::vector<PresetData> presets = []()
    {
        std::vector<PresetData> list;
        list.reserve(510);
        preset_bank::appendPart1(list);
        preset_bank::appendPart2(list);
        preset_bank::appendPart3(list);
        preset_bank::appendPart4(list);
        return list;
    }();
    return presets;
}

static void resetAllToNeutralDefaults(juce::AudioProcessorValueTreeState& apvts)
{
    for (auto* param : apvts.processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
            ranged->setValueNotifyingHost(ranged->getDefaultValue());
    }
}

void FactoryPresets::applyPreset(const PresetData& preset,
                                 juce::AudioProcessorValueTreeState& apvts,
                                 WavetableBank& bank)
{
    resetAllToNeutralDefaults(apvts);

    for (const auto& kv : preset.params)
    {
        if (auto* p = apvts.getParameter(kv.first))
        {
            float norm = p->convertTo0to1(kv.second);
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
        }
    }

    if (!preset.customHarmonicsAStart.empty())
        bank.setCustomHarmonics(0, preset.customHarmonicsAStart,
                                preset.customHarmonicsAEnd.empty() ? preset.customHarmonicsAStart : preset.customHarmonicsAEnd,
                                preset.name + " A");
    if (!preset.customHarmonicsBStart.empty())
        bank.setCustomHarmonics(1, preset.customHarmonicsBStart,
                                preset.customHarmonicsBEnd.empty() ? preset.customHarmonicsBStart : preset.customHarmonicsBEnd,
                                preset.name + " B");
}

juce::var FactoryPresets::serializeCurrentStateToJson(juce::AudioProcessorValueTreeState& apvts,
                                                      const WavetableBank& bank,
                                                      const juce::String& name,
                                                      bool fullExactSerialization)
{
    auto* root = new juce::DynamicObject();
    root->setProperty("name", name);

    auto isOn = [&](const char* id) -> bool
    {
        auto* v = apvts.getRawParameterValue(id);
        return v != nullptr && v->load(std::memory_order_relaxed) >= 0.5f;
    };

    // Compact, high-signal serialization: include all active modules & non-default params so AI EVOLVE sees exact sound anatomy without 100 noisy off-module knobs!
    const bool oscBOn   = isOn(ParamID::oscBOn);
    const bool subOn    = isOn(ParamID::subOn);
    const bool noiseOn  = isOn(ParamID::noiseOn);
    const bool flt2On   = isOn(ParamID::flt2On);
    const bool arpOn    = isOn(ParamID::arpOn);
    const bool chorusOn = isOn(ParamID::fxChorusOn);
    const bool distOn   = isOn(ParamID::fxDistOn);
    const bool phaserOn = isOn(ParamID::fxPhaserOn);
    const bool delayOn  = isOn(ParamID::fxDelayOn);
    const bool reverbOn = isOn(ParamID::fxReverbOn);
    const bool eqOn     = isOn(ParamID::fxEqOn);
    const bool vhsOn    = isOn(ParamID::fxVhsOn);
    const bool ottOn    = isOn(ParamID::fxOttOn);
    const bool shimOn   = isOn(ParamID::fxShimmerOn);
    const bool pumpOn   = isOn(ParamID::fxPumpOn);

    auto* paramsObj = new juce::DynamicObject();
    for (auto* param : apvts.processor.getParameters())
    {
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(param))
        {
            const juce::String id = ranged->getParameterID();
            float norm = ranged->getValue();
            float defNorm = ranged->getDefaultValue();
            float val = ranged->convertFrom0to1(norm);

            // Skip inactive module sub-parameters to keep EVOLVE context razor-sharp.
            // Classic hardware models re-purpose module params (flt2_*, sub_*, noise_*, oscb_*, mod*_amt) as dedicated
            // front-panel controls, so module gating only applies to the generic Larus Default engine!
            const int curSerModel = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::synthModel)->load(std::memory_order_relaxed)));
            const bool genericEngine = (curSerModel == Model_LarusDefault);
            if (!fullExactSerialization)
            {
                if (genericEngine)
                {
            if (!oscBOn   && id.startsWith("oscb_") && id != "oscb_on") continue;
            if (!subOn    && curSerModel != Model_OracleV && curSerModel != Model_Helios8 && curSerModel != Model_Solstice80 && curSerModel != Model_Aurelia106 && curSerModel != Model_TitanXa && curSerModel != Model_MonolithD && curSerModel != Model_Patchwerk2600 && curSerModel != Model_Viper20 && curSerModel != Model_Acidline303 && curSerModel != Model_Pulse101 && curSerModel != Model_NomadII && curSerModel != Model_Vektor7 && curSerModel != Model_ClavierII && curSerModel != Model_Hexa6 && curSerModel != Model_PageIIx && curSerModel != Model_Linear50 && curSerModel != Model_MeridianM1 && curSerModel != Model_VirtuosoVL1 && curSerModel != Model_Colossus55 && curSerModel != Model_Cobalt22 && curSerModel != Model_PhaseZ1 && curSerModel != Model_PutneyVCS3 && id.startsWith("sub_")  && id != "sub_on")  continue;
            if (!noiseOn  && curSerModel != Model_Viper20 && curSerModel != Model_Pulse101 && curSerModel != Model_NomadII && curSerModel != Model_PhaseZ1 && curSerModel != Model_PutneyVCS3 && id.startsWith("noise_")&& id != "noise_on")continue;
            if (!flt2On   && curSerModel != Model_OracleV && curSerModel != Model_Helios8 && curSerModel != Model_Solstice80 && curSerModel != Model_Aurelia106 && curSerModel != Model_TitanXa && curSerModel != Model_MonolithD && curSerModel != Model_Patchwerk2600 && curSerModel != Model_Viper20 && curSerModel != Model_Pulse101 && curSerModel != Model_NomadII && curSerModel != Model_Vektor7 && curSerModel != Model_ClavierII && curSerModel != Model_Hexa6 && curSerModel != Model_MeridianM1 && curSerModel != Model_VirtuosoVL1 && curSerModel != Model_Colossus55 && curSerModel != Model_Cobalt22 && curSerModel != Model_PhaseZ1 && curSerModel != Model_PutneyVCS3 && id.startsWith("flt2_") && id != "flt2_on") continue;
            if (!arpOn    && id.startsWith("arp_")  && id != "arp_on" && id != "arp_humanize") continue;
            if (!chorusOn && id.startsWith("fx_chorus_") && id != "fx_chorus_on") continue;
            if (!distOn   && id.startsWith("fx_dist_")   && id != "fx_dist_on")   continue;
            if (!phaserOn && id.startsWith("fx_phaser_") && id != "fx_phaser_on") continue;
            if (!delayOn  && id.startsWith("fx_delay_")  && id != "fx_delay_on")  continue;
            if (!reverbOn && id.startsWith("fx_reverb_") && id != "fx_reverb_on") continue;
            if (!eqOn     && id.startsWith("fx_eq_")     && id != "fx_eq_on")     continue;
            if (!vhsOn    && id.startsWith("fx_vhs_")    && id != "fx_vhs_on")    continue;
            if (!ottOn    && id.startsWith("fx_ott_")    && id != "fx_ott_on")    continue;
            if (!shimOn   && id.startsWith("fx_shimmer_")&& id != "fx_shimmer_on")continue;
            if (!pumpOn   && id.startsWith("fx_pump_")   && id != "fx_pump_on")   continue;
            }
            else
            {
                // Classic models: FX sub-params are still gated by their real FX switches (shared master FX rack)
                if (!chorusOn && id.startsWith("fx_chorus_") && id != "fx_chorus_on") continue;
                if (!distOn   && id.startsWith("fx_dist_")   && id != "fx_dist_on")   continue;
                if (!phaserOn && id.startsWith("fx_phaser_") && id != "fx_phaser_on") continue;
                if (!eqOn     && id.startsWith("fx_eq_")     && id != "fx_eq_on")     continue;
                if (!vhsOn    && id.startsWith("fx_vhs_")    && id != "fx_vhs_on")    continue;
                if (!ottOn    && id.startsWith("fx_ott_")    && id != "fx_ott_on")    continue;
                if (!shimOn   && id.startsWith("fx_shimmer_")&& id != "fx_shimmer_on")continue;
                if (!pumpOn   && id.startsWith("fx_pump_")   && id != "fx_pump_on")   continue;
                }

                // Skip inactive mod slots (compact AI context only; full user preset saves preserve every parameter verbatim!)
                if (genericEngine && id.startsWith("mod") && id.length() >= 8)
                {
                    int slotIdx = id.substring(3, 4).getIntValue();
                    if (slotIdx >= 1 && slotIdx <= 8)
                    {
                        auto* srcV = apvts.getRawParameterValue(ParamID::modSrc(slotIdx));
                        if (srcV && srcV->load(std::memory_order_relaxed) < 0.5f)
                            continue;
                    }
                }

                // Always keep core active params & anything differing from default (full save writes ALL params so Classic Init never clobbers defaults!)
                const bool isCore = id.startsWith("osca_") || id.startsWith("flt_") || id.startsWith("env1_")
                                 || id == "poly_mode" || id == "glide_time" || id == "vintage_drift"
                                 || id.endsWith("_on");
                if (!isCore && std::abs(norm - defNorm) < 1e-4f)
                    continue;
            }

            paramsObj->setProperty(id, std::round(static_cast<double>(val) * 10000.0) / 10000.0);
        }
    }
    root->setProperty("params", juce::var(paramsObj));

    // Include custom harmonics only when AI Custom A/B wavetable is actually used
    int engA = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAEngine)->load()));
    int wtA  = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscAWt)->load()));
    auto vecToArray = [](const std::vector<float>& v)
    {
        juce::Array<juce::var> arr;
        for (float f : v) arr.add(std::round(static_cast<double>(f) * 1000.0) / 1000.0);
        return juce::var(arr);
    };
    if (engA == Engine_Wavetable && wtA == 8)
    {
        root->setProperty("customHarmonicsAStart", vecToArray(bank.getCustomHarmonicsStart(0)));
        root->setProperty("customHarmonicsAEnd",   vecToArray(bank.getCustomHarmonicsEnd(0)));
    }
    if (oscBOn)
    {
        int engB = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscBEngine)->load()));
        int wtB  = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::oscBWt)->load()));
        if (engB == Engine_Wavetable && wtB == 9)
        {
            root->setProperty("customHarmonicsBStart", vecToArray(bank.getCustomHarmonicsStart(1)));
            root->setProperty("customHarmonicsBEnd",   vecToArray(bank.getCustomHarmonicsEnd(1)));
        }
    }

    return juce::var(root);
}

static int parseEngineNameFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase();
    if (low.contains("analog") || low.contains("va")) return Engine_Analog;
    if (low.contains("wave") || low.contains("wt"))   return Engine_Wavetable;
    if (low.contains("fm"))                           return Engine_FM;
    if (low.contains("phys") || low.contains("pluck") || low.contains("string") || low.contains("karplus")) return Engine_Physical;
    if (low.contains("add") || low.contains("organ") || low.contains("choir")) return Engine_Additive;
    if (low.contains("gran") || low.contains("samp") || low.contains("grain")) return Engine_Granular;
    return -1;
}

static int parseModSrcFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low == "off" || low == "none") return ModSrc_Off;
    if (low.contains("env1")) return ModSrc_Env1;
    if (low.contains("env2")) return ModSrc_Env2;
    if (low.contains("env3")) return ModSrc_Env3;
    if (low.contains("lfo1")) return ModSrc_Lfo1;
    if (low.contains("lfo2")) return ModSrc_Lfo2;
    if (low.contains("lfo3")) return ModSrc_Lfo3;
    if (low.contains("vel"))  return ModSrc_Velocity;
    if (low.contains("mod") || low == "mw") return ModSrc_ModWheel;
    if (low.contains("macro1") || low == "m1") return ModSrc_Macro1;
    if (low.contains("macro2") || low == "m2") return ModSrc_Macro2;
    if (low.contains("macro3") || low == "m3") return ModSrc_Macro3;
    if (low.contains("macro4") || low == "m4") return ModSrc_Macro4;
    if (low.contains("after") || low == "at" || low.contains("press")) return ModSrc_Aftertouch;
    if (low.contains("slide") || low.contains("mpe") || low.contains("timbre")) return ModSrc_Slide;
    return -1;
}

static int parseModDstFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low == "none" || low == "off") return ModDst_None;
    if (low.contains("flt2") || low.contains("filter2")) return ModDst_Flt2Cutoff;
    if (low.contains("cut") || low == "filter" || low == "flt") return ModDst_FltCutoff;
    if (low.contains("res")) return ModDst_FltRes;
    if (low.contains("drv") || low.contains("drive")) return ModDst_FltDrive;
    if (low.contains("osca") && low.contains("pos")) return ModDst_OscAWtPos;
    if (low.contains("osca") && low.contains("warp")) return ModDst_OscAWarp;
    if (low.contains("osca") && low.contains("pitch")) return ModDst_OscAPitch;
    if (low.contains("osca") && (low.contains("lvl") || low.contains("level"))) return ModDst_OscALevel;
    if (low.contains("osca") && low.contains("det")) return ModDst_OscADetune;
    if (low.contains("oscb") && low.contains("pos")) return ModDst_OscBWtPos;
    if (low.contains("oscb") && low.contains("warp")) return ModDst_OscBWarp;
    if (low.contains("oscb") && low.contains("pitch")) return ModDst_OscBPitch;
    if (low.contains("oscb") && (low.contains("lvl") || low.contains("level"))) return ModDst_OscBLevel;
    if (low.contains("oscb") && low.contains("det")) return ModDst_OscBDetune;
    if (low.contains("sub")) return ModDst_SubLevel;
    if (low.contains("noise") || low.contains("nz")) return ModDst_NoiseLevel;
    if (low.contains("pan")) return ModDst_MasterPan;
    if (low.contains("rev")) return ModDst_ReverbMix;
    if (low.contains("del")) return ModDst_DelayMix;
    if (low.contains("pitch")) return ModDst_OscAPitch;
    if (low.contains("pos")) return ModDst_OscAWtPos;
    return -1;
}

static int parseFilterModeFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low.contains("lp24") || low.contains("lowpass24") || low == "24db") return 1;
    if (low.contains("lp12") || low.contains("lowpass") || low == "lp") return 0;
    if (low.contains("hp24") || low.contains("highpass24")) return 3;
    if (low.contains("hp") || low.contains("highpass")) return 2;
    if (low.contains("bp") || low.contains("band")) return 4;
    if (low.contains("notch")) return 5;
    if (low.contains("comb")) return 6;
    if (low.contains("formant")) return 7;
    return -1;
}

static int parseSynthModelFuzzy(const juce::String& s)
{
    auto low = s.toLowerCase().removeCharacters(" _-");
    if (low.contains("oracle") || low.contains("prophet")) return Model_OracleV;
    if (low.contains("helios") || low.contains("jupiter") || low.contains("jp8")) return Model_Helios8;
    if (low.contains("solstice") || low.contains("cs80")) return Model_Solstice80;
    if (low.contains("aurelia") || low.contains("juno") || low.contains("106") || low.contains("juno60")) return Model_Aurelia106;
    if (low.contains("titanx8") || low.contains("obx8") || low.contains("oberheimx8") || low.contains("cem3320")) return Model_TitanX8;
    if (low.contains("titan") || low.contains("obxa") || low.contains("oberheim")) return Model_TitanXa;
    if (low.contains("grandm") || low.contains("grandmother") || low.contains("grandmodular") || low.contains("905spring")) return Model_GrandM;
    if (low.contains("brute12") || low.contains("polybrute") || low.contains("arturiapoly") || low.contains("morphee") || low.contains("metalizer") || low.contains("steinerparker") || low.contains("fulltouch")) return Model_Brute12;
    if (low.contains("magneom1") || low.contains("ondemagnetique") || low == "om1" || low.contains("om1cassette") || low.contains("cassettesynth") || low.contains("kasetsynth")) return Model_MagneOM1;
    if (low.contains("substation") || low.contains("bassstation") || low.contains("novation") || low.contains("swifty") || low.contains("afxstation") || low.contains("afxmode") || low == "bs2" || low == "bsii") return Model_SubStationII;
    if (low.contains("putney") || low.contains("vcs3") || low.contains("synthi") || low.contains("ems") || low.contains("zinovieff") || low.contains("pinmatrix") || low.contains("trapezoid")) return Model_PutneyVCS3;
    if (low.contains("chromaplane") || low.contains("haloplane") || low.contains("komaelektronik") || low.contains("passepartout") || low.contains("electromagnetic") || low.contains("pickupcoil") || low.contains("sighingdelay")) return Model_ChromaPlane;
    if (low.contains("nordiclead") || low.contains("nordlead") || low.contains("clavia") || low.contains("nordrack") || low.contains("swedishva") || low.contains("pitchstick")) return Model_NordicLead;
    if (low.contains("subharmonix") || low.contains("subharmonicon") || low.contains("trautonium") || low.contains("schillinger") || low.contains("rhythmicon") || low.contains("polyrhythm") || low.contains("subharmonic")) return Model_Subharmonix;
    if (low.contains("velotron") || low.contains("vt4000") || low.contains("mellomicro") || low.contains("m4000d") || low.contains("mellotron") || low.contains("chamberlin") || low.contains("strawberryfields") || low.contains("3violins") || low.contains("8voicechoir")) return Model_MelloMicro;
    if (low.contains("matrixii") || low.contains("mxii") || low.contains("syntrx") || low.contains("ericasynth") || low.contains("sharkfin") || low.contains("112db") || low.contains("balticmatrix")) return Model_MatrixII;
    if (low.contains("cosmograph") || low.contains("cg01") || low.contains("uranograph") || low.contains("clank") || low.contains("utonal") || low.contains("frippertronics") || low.contains("karplusdelay")) return Model_Cosmograph;
    if (low.contains("leviathan") || low.contains("lv08") || low.contains("hydrasynth") || low.contains("ashun") || low.contains("wavescan") || low.contains("wavstack") || low.contains("phazdiff") || low.contains("pwsqeez") || low.contains("pwasm")) return Model_Leviathan8;
    if (low.contains("opbox") || low.contains("op16") || low.contains("digitone") || (low.contains("elektron") && !low.contains("elektronik")) || low.contains("wavetone") || low.contains("swarmer") || low.contains("fmdrum") || low.contains("supervoid") || low.contains("fmtone")) return Model_OpBoxII;
    if (low == "lowline" || low.contains("lowline") || low.contains("ll4") || low == "slap" || low.contains("slappm1") || low.contains("slapbass") || low.contains("marcusmiller") || low.contains("jbass") || low.contains("jazzbass") || low.contains("stingray") || low.contains("thumbpop") || low.contains("fretclank")) return Model_Slap;
    if (low == "bratty" || low.contains("bratty") || low == "br1" || low.contains("trumpet") || low.contains("trompet") || low.contains("trombone") || low.contains("trombon") || low.contains("flugelhorn") || low.contains("frenchhorn") || low.contains("tuba") || low.contains("saxophone") || low.contains("saksafon") || low.contains("altosax") || low.contains("tenorsax") || low.contains("clarinet") || low.contains("klarnet") || low.contains("oboe") || low.contains("obua") || low.contains("flute") || low.contains("flut") || low.contains("piccolo") || low.contains("pikolo") || low.contains("woodwind") || low.contains("brasssection")) return Model_Bratty;
    if (low.contains("colossus") || low.contains("system55") || low.contains("moogmodular") || low.contains("modular55") || low.contains("914ffb") || low.contains("960seq")) return Model_Colossus55;
    if (low.contains("monolith") || low.contains("minimoog") || low.contains("moog") || low.contains("modeld")) return Model_MonolithD;
    if (low.contains("patchwerk") || low.contains("2600") || low.contains("arp2600")) return Model_Patchwerk2600;
    if (low.contains("hexa") || low.contains("polysix") || low.contains("poly6") || low.contains("ps6")) return Model_Hexa6;
    if (low.contains("meridian") || low.contains("korgm1") || low == "m1" || low.contains("m1workstation") || low.contains("piano16") || low.contains("organ2")) return Model_MeridianM1;
    if (low.contains("viper") || low.contains("ms20") || low.contains("korg")) return Model_Viper20;
    if (low.contains("acidline") || low.contains("303") || low.contains("tb303")) return Model_Acidline303;
    if (low.contains("pulse101") || low.contains("sh101") || low.contains("101")) return Model_Pulse101;
    if (low.contains("modelv") || low.contains("chimera") || low.contains("vocal")) return Model_ModelV;
    if (low.contains("nomad") || low.contains("odyssey")) return Model_NomadII;
    if (low.contains("vektor") || low.contains("dx7") || low.contains("yamahadx")) return Model_Vektor7;
    if (low.contains("clavier") || low.contains("synclavier") || low.contains("ned")) return Model_ClavierII;
    if (low.contains("pageiix") || low.contains("fairlight") || low.contains("cmi")) return Model_PageIIx;
    if (low.contains("linear50") || low.contains("d50") || low.contains("fantasia") || low.contains("pizzagogo")) return Model_Linear50;
    if (low.contains("virtuoso") || low.contains("vl1") || low.contains("yamahavl") || low.contains("virtualacoustic")) return Model_VirtuosoVL1;
    if (low.contains("cobalt") || low.contains("ppg") || low.contains("wave22") || low.contains("wave2.2") || low.contains("wolfgangpalm")) return Model_Cobalt22;
    if (low.contains("phasez1") || low.contains("cz101") || low.contains("casio")) return Model_PhaseZ1;
    if (low.contains("hypertwin") || low.contains("supergemini") || low.contains("udo")) return Model_HyperTwin;
    if (low.contains("clavinet") || low.contains("hohner") || low == "clav" || low.contains("clavd6") || low.contains("superstition")) return Model_Clav;
    if (low.contains("larus") || low.contains("default")) return Model_LarusDefault;
    return -1;
}

static juce::String resolveParamAlias(const juce::String& rawKey)
{
    juce::String k = rawKey.trim().toLowerCase();
    if (k == "model" || k == "synth" || k == "instrument" || k == "synthmodel") return ParamID::synthModel;
    if (k == "cutoff" || k == "filter_cutoff" || k == "flt1_cutoff") return ParamID::fltCutoff;
    if (k == "resonance" || k == "res" || k == "filter_res" || k == "flt1_res") return ParamID::fltRes;
    if (k == "filter_mode" || k == "flt1_mode") return ParamID::fltMode;
    if (k == "filter_drive" || k == "flt1_drive") return ParamID::fltDrive;
    if (k == "filter_on" || k == "flt1_on") return ParamID::fltOn;
    if (k == "attack" || k == "amp_attack") return ParamID::envAttack(1);
    if (k == "decay" || k == "amp_decay") return ParamID::envDecay(1);
    if (k == "sustain" || k == "amp_sustain") return ParamID::envSustain(1);
    if (k == "release" || k == "amp_release") return ParamID::envRelease(1);
    if (k == "glide" || k == "portamento") return ParamID::glideTime;
    if (k == "vintage" || k == "analog_drift" || k == "drift") return ParamID::vintageDrift;
    if (k == "mpe") return ParamID::mpeEnabled;
    if (k == "unison") return ParamID::oscAUnison;
    if (k == "detune") return ParamID::oscADetune;
    if (k == "reverb_on") return ParamID::fxReverbOn;
    if (k == "reverb_mix") return ParamID::fxReverbMix;
    if (k == "reverb_size") return ParamID::fxReverbSize;
    if (k == "delay_on") return ParamID::fxDelayOn;
    if (k == "delay_mix") return ParamID::fxDelayMix;
    if (k == "chorus_on") return ParamID::fxChorusOn;
    if (k == "chorus_mix") return ParamID::fxChorusMix;
    if (k == "dist_on" || k == "distortion_on") return ParamID::fxDistOn;
    if (k == "dist_drive" || k == "distortion_drive") return ParamID::fxDistDrive;
    if (k == "dist_mix" || k == "distortion_mix") return ParamID::fxDistMix;
    if (k == "vhs_on") return ParamID::fxVhsOn;
    if (k == "ott_on") return ParamID::fxOttOn;
    if (k == "shimmer_on") return ParamID::fxShimmerOn;
    if (k == "pump_on") return ParamID::fxPumpOn;
    return k;
}

static int parseChoiceFuzzy(const juce::AudioParameterChoice& choice, const juce::String& strVal)
{
    // 1. Exact case-insensitive match
    int exact = choice.choices.indexOf(strVal, true);
    if (exact >= 0) return exact;

    // 2. Normalized substring match (handles "WarmTube" vs "Warm Tube", "1/8", "Min9" vs "Minor 9", "SoftFold" vs "Soft Fold", "Tri" vs "Triangle")
    juce::String needle = strVal.toLowerCase().removeCharacters(" _-");
    if (needle.isEmpty()) return -1;
    for (int i = 0; i < choice.choices.size(); ++i)
    {
        juce::String hay = choice.choices[i].toLowerCase().removeCharacters(" _-");
        if (hay == needle || hay.contains(needle) || (hay.length() >= 3 && needle.contains(hay)))
            return i;
    }
    return -1;
}

bool FactoryPresets::applyFromJson(const juce::var& json,
                                   juce::AudioProcessorValueTreeState& apvts,
                                   WavetableBank& bank,
                                   juce::String& outPresetName,
                                   juce::String& outDescription,
                                   bool preserveExistingState,
                                   bool applyAiSafetyClamps)
{
    if (!json.isObject())
        return false;

    outPresetName  = json.getProperty("name", "AI Synth Patch").toString();
    outDescription = json.getProperty("description", "").toString();

    juce::var paramsVar = json.getProperty("params", juce::var());
    const juce::var& paramSource = paramsVar.isObject() ? paramsVar : json;
    auto* obj = paramSource.getDynamicObject();
    if (!obj) return false;

    // Detect the target synth model up-front (root keys or params) so DESIGN NEW starts from that machine's
    // authentic init state instead of generic APVTS defaults (e.g. flt2_mode default 2 = Titan Xa SPLIT / Grand M DRONE!)
    auto detectModel = [&]() -> int
    {
        auto parseModelVar = [](const juce::var& v) -> int
        {
            if (v.isInt() || v.isInt64() || v.isDouble())
            {
                const int m = static_cast<int>(std::round(static_cast<double>(v)));
                return (m >= 0 && m < static_cast<int>(Model_Count)) ? m : -1;
            }
            if (v.isString())
                return parseSynthModelFuzzy(v.toString());
            return -1;
        };
        for (const auto& prop : obj->getProperties())
            if (resolveParamAlias(prop.name.toString()) == juce::String(ParamID::synthModel))
                if (const int m = parseModelVar(prop.value); m >= 0) return m;
        if (auto* rootObj = json.getDynamicObject())
            for (const char* rk : { "synth_model", "synthModel", "synth", "instrument", "model" })
                if (rootObj->hasProperty(rk))
                    if (const int m = parseModelVar(rootObj->getProperty(rk)); m >= 0) return m;
        return -1;
    };

    // In DESIGN NEW mode, start from a clean neutral slate (or explicit basePresetIndex if caller supplied one).
    // In EVOLVE / Quick Polish Chip mode (preserveExistingState=true), apply as clean delta without wiping existing sound!
    if (!preserveExistingState)
    {
        bool appliedBase = false;
        auto baseIdxVar = json.getProperty("basePresetIndex", juce::var());
        if (baseIdxVar.isInt() || baseIdxVar.isInt64())
        {
            int idx = static_cast<int>(baseIdxVar);
            const auto& all = getAll();
            if (idx >= 0 && idx < static_cast<int>(all.size()))
            {
                applyPreset(all[static_cast<size_t>(idx)], apvts, bank);
                appliedBase = true;
            }
        }
        if (!appliedBase)
        {
            resetAllToNeutralDefaults(apvts);
            const int targetModel = detectModel();
            if (targetModel > Model_LarusDefault)
            {
                for (const auto& kv : getClassicInitParams(targetModel))
                {
                    if (auto* p = apvts.getParameter(kv.first))
                        p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, p->convertTo0to1(kv.second)));
                }
            }
        }
    }

    // Track explicitly provided canonical keys + parsed values so we can auto-enable any module whose knobs AI sculpted!
    std::map<juce::String, float> provided;
    int appliedCount = 0;

    auto setParamDirect = [&](const juce::String& paramId, float rawVal)
    {
        if (auto* p = apvts.getParameter(paramId))
        {
            float norm = p->convertTo0to1(rawVal);
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
        }
    };

    // Also honor root-level "synth_model" / "synthModel" / "synth" / "instrument" / "model" if AI put it next to "name"!
    if (auto* rootObj = json.getDynamicObject())
    {
        static const char* kRootSynthKeys[5] = { "synth_model", "synthModel", "synth", "instrument", "model" };
        for (const char* rk : kRootSynthKeys)
        {
            if (rootObj->hasProperty(rk))
            {
                auto v = rootObj->getProperty(rk);
                float smVal = -1.0f;
                if (v.isInt() || v.isInt64() || v.isDouble())
                    smVal = static_cast<float>(static_cast<double>(v));
                else if (v.isString())
                {
                    int parsed = parseSynthModelFuzzy(v.toString());
                    if (parsed >= 0) smVal = static_cast<float>(parsed);
                }
                if (smVal >= 0.0f && smVal < static_cast<float>(Model_Count))
                {
                    setParamDirect(ParamID::synthModel, smVal);
                    provided[ParamID::synthModel] = smVal;
                    break;
                }
            }
        }
    }

    const int detectedSmBeforeLoop = detectModel();
    for (const auto& prop : obj->getProperties())
    {
        juce::String id = resolveParamAlias(prop.name.toString());
        if (auto* p = apvts.getParameter(id))
        {
            float rawVal = 0.0f;
            if (prop.value.isBool())
                rawVal = static_cast<bool>(prop.value) ? 1.0f : 0.0f;
            else if (prop.value.isInt() || prop.value.isInt64() || prop.value.isDouble())
                rawVal = static_cast<float>(static_cast<double>(prop.value));
            else if (prop.value.isString())
            {
                juce::String strVal = prop.value.toString().trim();
                if (id == ParamID::synthModel)
                {
                    int sm = parseSynthModelFuzzy(strVal);
                    rawVal = (sm >= 0) ? static_cast<float>(sm) : strVal.getFloatValue();
                }
                else if (id == ParamID::oscAEngine || id == ParamID::oscBEngine)
                {
                    int eng = parseEngineNameFuzzy(strVal);
                    rawVal = (eng >= 0) ? static_cast<float>(eng) : strVal.getFloatValue();
                }
                else if (id.startsWith("mod") && id.endsWith("_src"))
                {
                    int ms = parseModSrcFuzzy(strVal);
                    rawVal = (ms >= 0) ? static_cast<float>(ms) : strVal.getFloatValue();
                }
                else if (id.startsWith("mod") && id.endsWith("_dst"))
                {
                    int md = parseModDstFuzzy(strVal);
                    rawVal = (md >= 0) ? static_cast<float>(md) : strVal.getFloatValue();
                }
                else if (id == ParamID::fltMode || id == ParamID::flt2Mode)
                {
                    int fm = parseFilterModeFuzzy(strVal);
                    rawVal = (fm >= 0) ? static_cast<float>(fm) : strVal.getFloatValue();
                }
                else if (id == ParamID::polyMode)
                {
                    auto low = strVal.toLowerCase();
                    if (low.contains("mono")) rawVal = 1.0f;
                    else if (low.contains("leg")) rawVal = 2.0f;
                    else if (low.contains("poly")) rawVal = 0.0f;
                    else rawVal = strVal.getFloatValue();
                }
                else if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(p))
                {
                    int idx = parseChoiceFuzzy(*choice, strVal);
                    rawVal = (idx >= 0) ? static_cast<float>(idx) : strVal.getFloatValue();
                }
                else if (dynamic_cast<juce::AudioParameterBool*>(p) != nullptr)
                {
                    auto low = strVal.toLowerCase();
                    rawVal = (low == "true" || low == "on" || low == "yes" || strVal.getFloatValue() >= 0.5f) ? 1.0f : 0.0f;
                }
                else
                {
                    rawVal = strVal.getFloatValue();
                }
            }

            // Safety Guard 1: If AI accidentally output normalized 0..1 for flt_cutoff / flt2_cutoff instead of Hz, convert log-Hz!
            if (applyAiSafetyClamps && (id == ParamID::fltCutoff || id == ParamID::flt2Cutoff) && rawVal > 0.0f && rawVal <= 1.0f)
                rawVal = 20.0f * std::pow(1000.0f, rawVal);

            // Safety Guard 2: Prevent extreme noisy/self-oscillating AI values (never truncate saved User Presets or repurposed hardware synth controls!)
            const int curSmForClamp = (detectedSmBeforeLoop >= 0)
                ? detectedSmBeforeLoop
                : static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::synthModel)->load()));
            if (applyAiSafetyClamps)
            {
                if (curSmForClamp == Model_LarusDefault)
                {
                    if (id == ParamID::noiseLevel) rawVal = juce::jlimit(0.0f, 0.35f, rawVal);
                    if (id == ParamID::fltRes || id == ParamID::flt2Res) rawVal = juce::jlimit(0.0f, 0.85f, rawVal);
                    if (id == ParamID::fltDrive || id == ParamID::flt2Drive) rawVal = juce::jlimit(0.0f, 0.65f, rawVal);
                    if (id == ParamID::oscALevel || id == ParamID::oscBLevel)
                        rawVal = juce::jlimit(0.0f, 0.85f, rawVal);
                }
                if (id == ParamID::fxDistDrive) rawVal = juce::jlimit(0.0f, 0.70f, rawVal);
                if (id == ParamID::fxDistMix)   rawVal = juce::jlimit(0.0f, 0.65f, rawVal);
            }

            float norm = p->convertTo0to1(rawVal);
            p->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, norm));
            provided[id] = rawVal;
            ++appliedCount;
        }
    }

    // Smart Auto-Activation: If AI sculpted parameters for a module (e.g. Reverb mix, Osc B, Sub, Filter 2, LFO Sync, Arp)
    // WITHOUT explicitly setting its '_on' switch to 0, automatically enable it so the AI's sonic vision is NEVER silently lost!
    auto wasExplicitlyOff = [&](const juce::String& onId) -> bool
    {
        auto it = provided.find(onId);
        return it != provided.end() && it->second < 0.5f;
    };
    auto hasPositive = [&](const juce::String& id, float thresh = 0.02f) -> bool
    {
        auto it = provided.find(id);
        return it != provided.end() && it->second > thresh;
    };
    auto hasAnyKey = [&](const juce::String& id) -> bool
    {
        return provided.find(id) != provided.end();
    };

    const int activeSmForAuto = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::synthModel)->load()));
    // Only auto-activate oscb_on / sub_on / flt2_on for AI patches on Model_LarusDefault (hardware synths repurpose these switches!)
    if (applyAiSafetyClamps && activeSmForAuto == Model_LarusDefault)
    {
        if (!wasExplicitlyOff(ParamID::oscBOn) && (hasPositive(ParamID::oscBLevel, 0.05f) || hasAnyKey(ParamID::oscBEngine)))
            setParamDirect(ParamID::oscBOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::subOn) && hasPositive(ParamID::subLevel, 0.05f))
            setParamDirect(ParamID::subOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::flt2On) && (hasAnyKey(ParamID::flt2Cutoff) || hasAnyKey(ParamID::flt2Mode)))
            setParamDirect(ParamID::flt2On, 1.0f);
    }
    if (applyAiSafetyClamps)
    {
        if (!wasExplicitlyOff(ParamID::fxChorusOn) && hasPositive(ParamID::fxChorusMix))
            setParamDirect(ParamID::fxChorusOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxDistOn) && (hasPositive(ParamID::fxDistMix) && hasPositive(ParamID::fxDistDrive, 0.05f)))
            setParamDirect(ParamID::fxDistOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxPhaserOn) && hasPositive(ParamID::fxPhaserMix))
            setParamDirect(ParamID::fxPhaserOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxDelayOn) && hasPositive(ParamID::fxDelayMix))
            setParamDirect(ParamID::fxDelayOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxReverbOn) && hasPositive(ParamID::fxReverbMix))
            setParamDirect(ParamID::fxReverbOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxVhsOn) && hasPositive(ParamID::fxVhsMix))
            setParamDirect(ParamID::fxVhsOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxOttOn) && hasPositive(ParamID::fxOttMix))
            setParamDirect(ParamID::fxOttOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxShimmerOn) && hasPositive(ParamID::fxShimmerMix))
            setParamDirect(ParamID::fxShimmerOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxPumpOn) && hasPositive(ParamID::fxPumpDepth, 0.05f))
            setParamDirect(ParamID::fxPumpOn, 1.0f);
        if (!wasExplicitlyOff(ParamID::fxEqOn)
            && ((hasAnyKey(ParamID::fxEqLow)  && std::abs(provided[ParamID::fxEqLow])  > 0.3f)
             || (hasAnyKey(ParamID::fxEqMid)  && std::abs(provided[ParamID::fxEqMid])  > 0.3f)
             || (hasAnyKey(ParamID::fxEqHigh) && std::abs(provided[ParamID::fxEqHigh]) > 0.3f)))
            setParamDirect(ParamID::fxEqOn, 1.0f);
        for (int l = 1; l <= 3; ++l)
        {
            if (!wasExplicitlyOff(ParamID::lfoSync(l)) && hasAnyKey(ParamID::lfoSyncDiv(l)))
                setParamDirect(ParamID::lfoSync(l), 1.0f);
        }
        if (!wasExplicitlyOff(ParamID::arpOn) && (hasAnyKey(ParamID::arpMode) || hasAnyKey(ParamID::arpRate)))
            setParamDirect(ParamID::arpOn, 1.0f);
    }

    auto readFloatArr = [&](const juce::String& key) -> std::vector<float>
    {
        std::vector<float> res;
        juce::var arr = json.getProperty(key, juce::var());
        if (arr.isArray())
        {
            for (int i = 0; i < arr.size() && i < 32; ++i)
                res.push_back(juce::jlimit(-1.0f, 1.0f, static_cast<float>(static_cast<double>(arr[i]))));
        }
        return res;
    };

    auto hA0 = readFloatArr("customHarmonicsAStart");
    auto hA1 = readFloatArr("customHarmonicsAEnd");
    if (!hA0.empty())
    {
        bank.setCustomHarmonics(0, hA0, hA1.empty() ? hA0 : hA1, outPresetName + " A");
        const int curSm = static_cast<int>(std::round(apvts.getRawParameterValue(ParamID::synthModel)->load()));
        if (curSm == Model_ClavierII || curSm == Model_PageIIx)
        {
            setParamDirect(ParamID::oscAWt, 7.0f); // Bank 7 = AI Custom 24H/32H!
        }
        else if (!hasAnyKey(ParamID::oscAEngine) || static_cast<int>(std::round(provided[ParamID::oscAEngine])) == Engine_Wavetable)
        {
            setParamDirect(ParamID::oscAEngine, static_cast<float>(Engine_Wavetable));
            setParamDirect(ParamID::oscAWt, 8.0f);
        }
    }

    auto hB0 = readFloatArr("customHarmonicsBStart");
    auto hB1 = readFloatArr("customHarmonicsBEnd");
    if (!hB0.empty())
    {
        bank.setCustomHarmonics(1, hB0, hB1.empty() ? hB0 : hB1, outPresetName + " B");
        if (!wasExplicitlyOff(ParamID::oscBOn)
            && (!hasAnyKey(ParamID::oscBEngine) || static_cast<int>(std::round(provided[ParamID::oscBEngine])) == Engine_Wavetable))
        {
            setParamDirect(ParamID::oscBOn, 1.0f);
            setParamDirect(ParamID::oscBEngine, static_cast<float>(Engine_Wavetable));
            setParamDirect(ParamID::oscBWt, 9.0f);
        }
    }

    // Final safety guarantee: never leave all 4 sound sources muted simultaneously
    auto isParamOn = [&](const char* pid) { auto* v = apvts.getRawParameterValue(pid); return v && v->load() >= 0.5f; };
    if (!isParamOn(ParamID::oscAOn) && !isParamOn(ParamID::oscBOn) && !isParamOn(ParamID::subOn) && !isParamOn(ParamID::noiseOn))
        setParamDirect(ParamID::oscAOn, 1.0f);

    return appliedCount > 0;
}

} // namespace larus
