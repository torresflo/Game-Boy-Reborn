#include "DebugHelpers.h"

#include <chrono>
#include <format>
#include <iostream>

LogLevel Log::currentLevel = LogLevel::All;
std::deque<LogEntry> Log::history;

void Log::setLevel(LogLevel level)
{
    Log::currentLevel = level;
}

LogLevel Log::getLevel()
{
    return Log::currentLevel;
}

bool Log::isEnabled(LogLevel level)
{
    return level >= Log::currentLevel;
}

const std::deque<LogEntry>& Log::getHistory()
{
    return history;
}

void Log::clearHistory()
{
    history.clear();
}

std::string Log::getCurrentTimestamp()
{
    auto now = std::chrono::current_zone()->to_local(std::chrono::system_clock::now());
    return std::format("{:%H:%M:%S}", std::chrono::floor<std::chrono::milliseconds>(now));
}
