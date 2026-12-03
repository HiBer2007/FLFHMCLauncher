#pragma once

#include <string>
#include <vector>

namespace flf {

enum class QuickBoxResult {
    Cancel = 0,
    Primary = 1,
    Secondary = 2,
};

struct QuickBoxButton {
    int id;
    std::wstring text;
};

/// A small dark, launcher-styled modal window. It deliberately does not use
/// MessageBox/TaskDialog so quick-start dialogs match the launcher instead of
/// looking like a Windows system error box.
QuickBoxResult showQuickBox(const std::wstring& title,
                            const std::wstring& heading,
                            const std::wstring& body,
                            const std::vector<QuickBoxButton>& buttons);

/// HTTPS GET helper used by the pre-launch update check. Returns an empty
/// string when the network is unavailable; callers must fail open (launch).
std::string httpGetText(const std::wstring& host, const std::wstring& path);

/// Extract the first string value for a flat JSON key. This is only for the
/// tiny update response, not a general JSON parser.
bool extractJsonString(const std::string& json, const std::string& key,
                       std::string& value);

/// Compare dotted numeric versions. Returns <0, 0, >0.
int compareVersions(const std::string& left, const std::string& right);

} // namespace flf
