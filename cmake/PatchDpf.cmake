# SPDX-License-Identifier: GPL-3.0-or-later
# small changes to DPF; running it twice changes nothing
function(t53_patch file old new)
    set(path "${DPF_DIR}/distrho/src/${file}")
    file(READ "${path}" src)
    string(FIND "${src}" "${new}" done)
    if(NOT done EQUAL -1)
        return()
    endif()
    string(FIND "${src}" "${old}" pos)
    if(pos EQUAL -1)
        message(FATAL_ERROR "DPF changed: patch for ${file} does not apply: ${old}")
    endif()
    string(REPLACE "${old}" "${new}" src "${src}")
    file(WRITE "${path}" "${src}")
endfunction()
# 1. tell the host about the reverb tail, otherwise it may cut the sound off
t53_patch(DistrhoPluginVST3.cpp "getTailSamples() const noexcept
    {
        return 0;" "getTailSamples() const noexcept
    {
        return static_cast<uint32_t>(fPlugin.getSampleRate() * 16.0);")
# 2. DPF adds 16 x 130 hidden parameters for MIDI controllers in front of the real ones, which floods the automation
#    list of the DAW. Only the six this instrument listens to are kept, for all channels together.
t53_patch(DistrhoPluginVST.hpp "MidiCC_start + 130 * 16" "MidiCC_start + 6")
t53_patch(DistrhoPluginVST.hpp "enum Vst3InternalParameters {" "static constexpr int kT53MidiCC[6] = { 1, 2, 11, 120, 123, 129 };
enum Vst3InternalParameters {")
t53_patch(DistrhoPluginVST3.cpp "const uint8_t cc = paramId % 130;" "const uint8_t cc = kT53MidiCC[paramId % 6];")
t53_patch(DistrhoPluginVST3.cpp "eventStorage.midi[0] = paramId / 130;" "eventStorage.midi[0] = 0;")
t53_patch(DistrhoPluginVST3.cpp "\"MIDI Ch. %d CC %d\", static_cast<uint8_t>(index / 130) + 1, index % 130" "\"MIDI CC %d\", kT53MidiCC[index % 6]")
t53_patch(DistrhoPluginVST3.cpp "\"Ch.%d CC%d\", index / 130 + 1, index % 130" "\"CC%d\", kT53MidiCC[index % 6]")
t53_patch(DistrhoPluginVST3.cpp "*id = kVst3InternalParameterMidiCC_start + channel * 130 + cc;
        return V3_TRUE;" "for (int i = 0; i < 6; ++i) if (kT53MidiCC[i] == cc) { *id = kVst3InternalParameterMidiCC_start + i; return V3_TRUE; }
        return V3_FALSE;")
# 3. a parameter moved by the plugin itself (Kontrol keyboard) goes to the host the way a hand in the window does; only called
#    on the main thread. Bit 30 and 29 of the number mark the start and the end of a movement.
t53_patch(DistrhoPluginVST3.cpp "    bool requestParameterValueChange(const uint32_t index, float)
    {
        fParameterValuesChangedDuringProcessing[kVst3InternalParameterBaseCount + index] = true;
        return true;" "    bool requestParameterValueChange(const uint32_t request, const float value)
    {
        const uint32_t index = request & 0xffff;
        const v3_param_id rindex = kVst3InternalParameterCount + index;
        DISTRHO_SAFE_ASSERT_RETURN(index < fParameterCount, false);
        if (request & (1u << 30))
            return fComponentHandler != nullptr && v3_cpp_obj(fComponentHandler)->begin_edit(fComponentHandler, rindex) == V3_OK;
        if (request & (1u << 29))
            return fComponentHandler != nullptr && v3_cpp_obj(fComponentHandler)->end_edit(fComponentHandler, rindex) == V3_OK;
        fCachedParameterValues[kVst3InternalParameterBaseCount + index] = value;
        fPlugin.setParameterValue(index, value);
       #if DISTRHO_PLUGIN_HAS_UI
        fParameterValueChangesForUI[kVst3InternalParameterBaseCount + index] = true;
       #endif
        return fComponentHandler != nullptr && v3_cpp_obj(fComponentHandler)->perform_edit(fComponentHandler, rindex, _getNormalizedParameterValue(index, value)) == V3_OK;")
# 4. the same reverb tail for Audio Units
t53_patch(DistrhoPluginAU.cpp
[[        // unwanted properties
        case kAudioUnitProperty_CPULoad:]]
[[        case kAudioUnitProperty_TailTime:
            DISTRHO_SAFE_ASSERT_UINT_RETURN(inScope == kAudioUnitScope_Global, inScope, kAudioUnitErr_InvalidScope);
            DISTRHO_SAFE_ASSERT_UINT_RETURN(inElement == 0, inElement, kAudioUnitErr_InvalidElement);
            outDataSize = sizeof(Float64);
            outWritable = false;
            return noErr;

        // unwanted properties
        case kAudioUnitProperty_CPULoad:]])
t53_patch(DistrhoPluginAU.cpp
[[        case kAudioUnitProperty_ClassInfo:
            *static_cast<CFPropertyListRef*>(outData) = retrieveClassInfo();]]
[[        case kAudioUnitProperty_TailTime:
            *static_cast<Float64*>(outData) = 16.0;
            return noErr;

        case kAudioUnitProperty_ClassInfo:
            *static_cast<CFPropertyListRef*>(outData) = retrieveClassInfo();]])
t53_patch(DistrhoPluginAU.cpp
[[        case kAudioUnitProperty_AudioChannelLayout:
        case kAudioUnitProperty_TailTime:
        case kAudioUnitProperty_SupportedChannelLayoutTags:]]
[[        case kAudioUnitProperty_AudioChannelLayout:
        case kAudioUnitProperty_SupportedChannelLayoutTags:]])
