#include "gameplay/LevelStorage.h"
#include "tinyxml2.h"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <random>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace game::editor {
namespace fs = std::filesystem;
namespace {

constexpr int schemaVersion = 1;
constexpr std::uintmax_t sizeLimit = 64 * 1024;

bool intAttribute(const tinyxml2::XMLElement& element, const char* key, int& result) {
    const char* attribute = element.Attribute(key);
    if (!attribute) return false;
    const auto* end = attribute + std::char_traits<char>::length(attribute);
    const auto parsed = std::from_chars(attribute,end,result);
    return parsed.ec == std::errc{} && parsed.ptr == end;
}

bool validSlot(int slot) { return slot >= 1 && slot <= LevelStorage::slotCount; }

bool replaceFile(const fs::path& temp, const fs::path& path, bool overwrite, std::error_code& ec) {
#ifdef _WIN32
    if (MoveFileExW(temp.c_str(),path.c_str(),overwrite ? MOVEFILE_REPLACE_EXISTING : 0)) return true;
    ec = std::error_code(static_cast<int>(GetLastError()),std::system_category());
#else
    if (overwrite) fs::rename(temp,path,ec);
    else fs::create_hard_link(temp,path,ec);
#endif
    return !ec;
}
}

fs::path LevelStorage::slotPath(int slot) const {
    return directory_ / ("kitchen-" + std::to_string(slot) + ".xml");
}

bool LevelStorage::exists(int slot) const {
    std::error_code ec;
    return validSlot(slot) && fs::exists(slotPath(slot),ec);
}

bool LevelStorage::save(int slot, const EditableLevel& level, bool overwrite, std::string& error) const {
    if (!validSlot(slot)) { error = "存档槽位无效"; return false; }
    const auto issues = validateParameters(level);
    if (!issues.empty()) { error = issues.front(); return false; }
    std::error_code ec;
    fs::create_directories(directory_,ec);
    if (ec) { error = "无法创建自定义关卡目录"; return false; }
    const auto path = slotPath(slot);
    if (!overwrite && fs::exists(path,ec)) { error = "该槽位已有文件，需要确认覆盖"; return false; }

    tinyxml2::XMLDocument xml;
    auto* root = xml.NewElement("kitchen");
    xml.InsertEndChild(root);
    root->SetAttribute("schemaVersion",schemaVersion);
    root->SetAttribute("name",level.name.c_str());
    root->SetAttribute("width",columns);
    root->SetAttribute("height",rows);
    root->SetAttribute("duration",level.duration);
    root->SetAttribute("target",level.target);
    root->SetAttribute("players",level.playerCount);
    root->SetAttribute("orders",level.orders);
    root->SetAttribute("preset",static_cast<int>(level.preset));
    root->SetAttribute("musicId",musicOptions[static_cast<int>(level.music)].id.data());
    for (const auto& object : level.objects) {
        auto* node = xml.NewElement("object");
        root->InsertEndChild(node);
        node->SetAttribute("kind",style(object.kind).id);
        node->SetAttribute("x",object.x);
        node->SetAttribute("y",object.y);
    }
    tinyxml2::XMLPrinter printed;
    xml.Print(&printed);
    // 先完整写入同目录临时文件，再替换正式槽，避免写入失败破坏旧档。
    auto temp = path;
    temp += "." + std::to_string(std::random_device{}()) + ".tmp";
    std::ofstream stream(temp,std::ios::binary | std::ios::trunc);
    stream.write(printed.CStr(),printed.CStrSize()-1);
    stream.close();
    const bool success = stream && replaceFile(temp,path,overwrite,ec);
    fs::remove(temp,ec);
    if (!success) error = "写入失败，原存档未替换";
    return success;
}

std::optional<EditableLevel> LevelStorage::load(int slot, std::string& error) const {
    error.clear();
    if (!validSlot(slot)) { error = "存档槽位无效"; return {}; }
    const auto path = slotPath(slot);
    std::error_code ec;
    const auto size = fs::file_size(path,ec);
    if (ec) { error = "槽位为空或无法读取"; return {}; }
    if (!size || size > sizeLimit) { error = "地图文件为空或超过 64 KB"; return {}; }
    std::ifstream stream(path,std::ios::binary);
    std::string bytes(static_cast<std::size_t>(size),'\0');
    if (!stream.read(bytes.data(),bytes.size()) || bytes.find('\0') != std::string::npos) {
        error = "地图文件读取失败";
        return {};
    }
    tinyxml2::XMLDocument xml;
    if (xml.Parse(bytes.data(),bytes.size()) != tinyxml2::XML_SUCCESS) { error = "地图 XML 已损坏"; return {}; }
    const auto* root = xml.RootElement();
    int version = 0;
    if (!root || std::string_view(root->Name()) != "kitchen" || root->NextSiblingElement() ||
        !intAttribute(*root,"schemaVersion",version) || version != schemaVersion) {
        error = "地图格式或版本不受支持";
        return {};
    }

    EditableLevel level;
    int width=0,height=0,preset=0;
    const char* name = root->Attribute("name");
    if (!name || !intAttribute(*root,"width",width) || !intAttribute(*root,"height",height) ||
        width != columns || height != rows || !intAttribute(*root,"duration",level.duration) ||
        !intAttribute(*root,"target",level.target) || !intAttribute(*root,"players",level.playerCount) ||
        !intAttribute(*root,"orders",level.orders) || !intAttribute(*root,"preset",preset)) {
        error = "缺少字段、参数类型不正确或地图尺寸不支持";
        return {};
    }
    level.name = name;
    level.preset = static_cast<Preset>(preset);
    if (const char* id = root->Attribute("musicId")) {
        const auto option = std::find_if(musicOptions.begin(),musicOptions.end(),
            [id](const MusicOption& entry) { return entry.id == id; });
        if (option == musicOptions.end()) error = "未知背景音乐，已恢复为 Baking Time";
        else level.music = static_cast<MusicChoice>(option - musicOptions.begin());
    }
    const auto issues = validateParameters(level);
    if (!issues.empty()) { error = issues.front(); return {}; }
    for (auto* node=root->FirstChildElement(); node; node=node->NextSiblingElement()) {
        const char* id = node->Attribute("kind");
        if (std::string_view(node->Name()) != "object" || !id || node->FirstChildElement()) {
            error = "未知地图对象格式";
            return {};
        }
        Object object{ObjectKind::Floor,0,0};
        while (object.kind != ObjectKind::Count && std::string_view(id) != style(object.kind).id)
            object.kind = static_cast<ObjectKind>(static_cast<int>(object.kind)+1);
        if (object.kind == ObjectKind::Count) { error = "未知地图对象：" + std::string(id); return {}; }
        if (!intAttribute(*node,"x",object.x) || !intAttribute(*node,"y",object.y) ||
            !bounds(object).inKitchen()) {
            error = "对象坐标越界或类型无效";
            return {};
        }
        const auto sizeBefore = level.objects.size();
        if (!place(level,object,error)) return {};
        if (sizeBefore == level.objects.size()) { error = "出生点重复"; return {}; }
    }
    return level;
}

} // namespace game::editor
