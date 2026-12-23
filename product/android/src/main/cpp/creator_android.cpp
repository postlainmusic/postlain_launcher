#include <jni.h>
#include <sstream>
#include <string>
#include <iomanip>
#include "../../../../../tools/windows_creator/wave.hpp"

extern "C" JNIEXPORT jstring JNICALL
Java_com_postlain_launcher_CreatorAnalyzer_nativeAnalyzeWavBytes(
    JNIEnv* env, jclass, jbyteArray wavBytes) {
    if (!wavBytes) return env->NewStringUTF("{\"error\":\"null_input\"}");
    jsize len = env->GetArrayLength(wavBytes);
    if (len <= 12) return env->NewStringUTF("{\"error\":\"truncated_wav\"}");
    std::string buf(static_cast<size_t>(len), '\0');
    env->GetByteArrayRegion(wavBytes, 0, len, reinterpret_cast<jbyte*>(buf.data()));
    try {
        std::istringstream iss(buf, std::ios::binary);
        auto a = postlain::creator::analyze(iss);
        std::ostringstream out;
        out << std::fixed << std::setprecision(5)
            << "{\"rateHz\":" << a.rate
            << ",\"bits\":" << a.bits
            << ",\"frames\":" << a.frames
            << ",\"channels\":" << a.channels.size()
            << ",\"stereoMeasured\":" << (a.stereoMeasured ? "true" : "false")
            << ",\"correlation\":" << a.correlation
            << ",\"channelStats\":[";
        for (size_t i = 0; i < a.channels.size(); ++i) {
            if (i > 0) out << ",";
            const auto& ch = a.channels[i];
            out << "{\"peak\":" << ch.peak
                << ",\"rms\":" << (a.frames ? ch.rms(a.frames) : 0.0)
                << ",\"dc\":" << (a.frames ? ch.dc(a.frames) : 0.0)
                << ",\"rails\":" << ch.rails
                << ",\"longestClipRun\":" << ch.longest << "}";
        }
        out << "]}";
        return env->NewStringUTF(out.str().c_str());
    } catch (const std::exception& e) {
        std::string msg = std::string("{\"error\":\"") + e.what() + "\"}";
        return env->NewStringUTF(msg.c_str());
    }
}
