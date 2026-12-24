// Apollon AI - constantes communes.
#pragma once

namespace apollon {

inline constexpr const char* kProgramName = "Apollon AI";
inline constexpr const char* kProgramVersion = "0.5.4";
inline constexpr const char* kUserAgent = "ApollonAI/0.5 (PS4)";
inline constexpr const char* kGroqBaseUrl = "https://api.groq.com/openai/v1";
inline constexpr const char* kGroqModelsUrl = "https://api.groq.com/openai/v1/models";

inline constexpr int kHttpsTimeoutMs = 15000;
inline constexpr int kWaitLimitMs = 30000;
inline constexpr int kChatTimeoutMs = 60000;
inline constexpr int kChatWaitLimitMs = 75000;
inline constexpr int kFrameSleepMs = 16;

inline constexpr int kScreenWidth = 1920;
inline constexpr int kScreenHeight = 1080;

}  // namespace apollon
