#include "presentation/map/FormalMapView.h"

#include "tinyxml2.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <sstream>
#include <fstream>
#include <cstdlib>

using namespace cocos2d;
namespace geometry = game::layout;
namespace fs = std::filesystem;

namespace restaurant::presentation {

std::optional<cocos2d::Vec2> FormalMapView::cooperativeSpawn() const
{
    if (explicitP2_) return explicitP2_;
    // 第二起点选在从原出生点可直达的空地，保证和原厨师位于同一可达区域。
    for (const auto& direction : {cocos2d::Vec2(1,0), cocos2d::Vec2(-1,0),
                                   cocos2d::Vec2(0,1), cocos2d::Vec2(0,-1)}) {
        bool clear = true;
        for (int distance = 1; distance <= 48 && clear; ++distance)
            clear = canOccupy(spawn_ + direction * static_cast<float>(distance),9);
        if (clear) return spawn_ + direction * 48.0F;
    }
    return {};
}
namespace {
void mapTrace(const char* message) { if (std::getenv("RESTAURANT_SMOKE_VIEW")) std::ofstream("smoke-trace.txt",std::ios::app) << message << '\n'; }
struct ImageTile { std::string path; int width = 16; int height = 16; };
std::string attr(const tinyxml2::XMLElement* e, const char* key) {
    const char* value = e ? e->Attribute(key) : nullptr;
    return value ? value : "";
}
std::string property(const tinyxml2::XMLElement* e, const char* key) {
    auto* props = e ? e->FirstChildElement("properties") : nullptr;
    for (auto* p = props ? props->FirstChildElement("property") : nullptr; p; p = p->NextSiblingElement("property")) {
        if (attr(p, "name") == key) return attr(p, "value");
    }
    return "";
}
Rect objectRect(const tinyxml2::XMLElement* e, float height) {
    const float x = e->FloatAttribute("x"), y = e->FloatAttribute("y");
    const float w = e->FloatAttribute("width"), h = e->FloatAttribute("height");
    return {x, height - y - h, w, h};
}
geometry::Point point(const Vec2& vec) { return {vec.x,vec.y}; }
geometry::Footprint footprint(const Rect& rect) {
    return {rect.origin.x,rect.origin.y,rect.size.width,rect.size.height};
}
std::string resourceKey(const fs::path& path) { return path.lexically_normal().generic_string(); }
} // namespace

bool FormalMapView::init() { return Node::init(); }

bool FormalMapView::load(const std::string& resource, std::string& error) {
    mapTrace("load entry");
    removeAllChildren(); stations_.clear(); obstacles_.clear(); reachableLayouts_.clear();
    movingStation_ = nullptr; movingArt_ = nullptr; explicitP2_.reset();
    const auto full = FileUtils::getInstance()->fullPathForFilename(resource);
    const auto xml = FileUtils::getInstance()->getStringFromFile(full);
    tinyxml2::XMLDocument document;
    if (xml.empty() || document.Parse(xml.c_str()) != tinyxml2::XML_SUCCESS) { error = "TMX read failed: " + resource; return false; }
    mapTrace("tmx parsed");
    auto* map = document.FirstChildElement("map");
    if (!map || attr(map, "orientation") != "orthogonal") { error = "Expected orthogonal TMX"; return false; }
    const int cols = map->IntAttribute("width"), rows = map->IntAttribute("height");
    const int tileW = map->IntAttribute("tilewidth"), tileH = map->IntAttribute("tileheight");
    const float mapH = static_cast<float>(rows * tileH);
    if (cols != 48 || rows != 32 || tileW != 16 || tileH != 16) { error = "Unexpected map dimensions"; return false; }
    setContentSize({static_cast<float>(cols * tileW), mapH});

    std::map<int, ImageTile> imageByGid;
    for (auto* ref = map->FirstChildElement("tileset"); ref; ref = ref->NextSiblingElement("tileset")) {
        mapTrace(attr(ref,"source").c_str());
        const int first = ref->IntAttribute("firstgid");
        const fs::path tsx = fs::path(resource).parent_path() / attr(ref, "source");
        const auto contents = FileUtils::getInstance()->getStringFromFile(resourceKey(tsx));
        mapTrace("tsx bytes loaded");
        tinyxml2::XMLDocument sheet;
        if (contents.empty() || sheet.Parse(contents.c_str()) != tinyxml2::XML_SUCCESS) { error = "TSX read failed: " + resourceKey(tsx); return false; }
        auto* root = sheet.FirstChildElement("tileset");
        for (auto* tile = root->FirstChildElement("tile"); tile; tile = tile->NextSiblingElement("tile")) {
            auto* image = tile->FirstChildElement("image");
            if (!image) continue;
            imageByGid[first + tile->IntAttribute("id")] = {resourceKey(tsx.parent_path() / attr(image, "source")),
                image->IntAttribute("width"), image->IntAttribute("height")};
        }
    }
    mapTrace("tsx parsed");

    const tinyxml2::XMLElement* moving = nullptr;
    for (auto* group = map->FirstChildElement("objectgroup"); group; group = group->NextSiblingElement("objectgroup"))
        if (attr(group,"name") == "MovingStove") moving = group;
    const int artId = moving ? std::stoi(property(moving,"artId")) : 0;
    const int collisionId = moving ? std::stoi(property(moving,"collisionId")) : 0;
    auto addImage = [&](int gid, float x, float y, float width, float height, int z, int objectId = 0) {
        auto it = imageByGid.find(gid);
        if (it == imageByGid.end()) return gid == 0;
        auto* sprite = Sprite::create(it->second.path);
        if (!sprite) { error = "PNG read failed: " + it->second.path; return false; }
        sprite->getTexture()->setAliasTexParameters();
        if (objectId) {
            sprite->setScaleX(width / it->second.width);
            sprite->setScaleY(height / it->second.height);
        }
        sprite->setPosition({x + width / 2.0F, y + height / 2.0F});
        addChild(sprite, z);
        if (objectId && objectId == artId) movingArt_ = sprite;
        return true;
    };
    int z = 0;
    for (auto* element = map->FirstChildElement(); element; element = element->NextSiblingElement()) {
        if (attr(element, "visible") == "0") continue;
        const std::string tag = element->Name();
        if (tag == "layer") {
            mapTrace(attr(element,"name").c_str());
            auto* data = element->FirstChildElement("data");
            if (!data || attr(data, "encoding") != "csv") continue;
            std::stringstream values(data->GetText() ? data->GetText() : "");
            for (int y = 0; y < rows; ++y) for (int x = 0; x < cols; ++x) {
                unsigned gid = 0; char comma = 0; values >> gid; values >> comma;
                if (gid && !addImage(static_cast<int>(gid), x * 16.0F, mapH - (y + 1) * 16.0F, 16, 16, z)) return false;
            }
            ++z;
        } else if (tag == "objectgroup") {
            const auto name = attr(element, "name");
            if (name == "Collision" || name == "InteractionPoints" || name == "PlayerSpawn" || name == "DebugLabels" || name == "FunctionalStations") continue;
            for (auto* obj = element->FirstChildElement("object"); obj; obj = obj->NextSiblingElement("object")) {
                const int gid = obj->IntAttribute("gid");
                if (gid && !addImage(gid, obj->FloatAttribute("x"), mapH - obj->FloatAttribute("y"),
                    obj->FloatAttribute("width"), obj->FloatAttribute("height"), z, obj->IntAttribute("id"))) return false;
            }
            ++z;
        }
    }
    mapTrace("visual layers built");
    for (auto* group = map->FirstChildElement("objectgroup"); group; group = group->NextSiblingElement("objectgroup")) {
        const auto name = attr(group, "name");
        if (name == "Collision") for (auto* obj = group->FirstChildElement("object"); obj; obj = obj->NextSiblingElement("object")) {
            if (obj->IntAttribute("id") == collisionId) movingObstacle_ = obstacles_.size();
            obstacles_.push_back(objectRect(obj,mapH));
        }
        if (name == "PlayerSpawn") { auto* obj = group->FirstChildElement("object"); if (obj) spawn_ = {obj->FloatAttribute("x"), mapH - obj->FloatAttribute("y")}; }
        if (name == "FunctionalStations") for (auto* obj = group->FirstChildElement("object"); obj; obj = obj->NextSiblingElement("object")) {
            FormalStation station;
            station.id = std::stoi(property(obj, "stationId")); station.type = property(obj, "objectType");
            station.name = property(obj, "displayName"); station.ingredient = property(obj, "ingredientType");
            station.bounds = objectRect(obj, mapH);
            stations_.push_back(station);
        }
        if (name == "InteractionPoints") for (auto* obj = group->FirstChildElement("object"); obj; obj = obj->NextSiblingElement("object")) {
            int id = std::stoi(property(obj, "stationId"));
            for (auto& station : stations_) if (station.id == id) station.interaction = {obj->FloatAttribute("x"), mapH - obj->FloatAttribute("y")};
        }
    }
    if (stations_.size() < 11 || obstacles_.empty()) { error = "Incomplete station/collision objects"; return false; }
    if (moving) {
        const auto stove = std::find_if(stations_.begin(),stations_.end(),[](const FormalStation& station) {
            return station.type == "CookingStove";
        });
        const auto p2 = cooperativeSpawn();
        std::vector<geometry::Footprint> fixed;
        for (std::size_t index=0; index<obstacles_.size(); ++index)
            if (index != movingObstacle_) fixed.push_back(footprint(obstacles_[index]));
        int index = 0;
        for (auto* obj = moving->FirstChildElement("object"); obj && index<3; obj = obj->NextSiblingElement("object"))
            candidates_[index++] = objectRect(obj,mapH);
        if (stove == stations_.end() || !movingArt_ || !p2 || index != 3 ||
            !candidates_[0].equals(stove->bounds) || !obstacles_[movingObstacle_].equals(stove->bounds)) {
            error = "流动炉灶配置不完整";
            return false;
        }
        movingStation_ = &*stove;
        for (const auto& candidate : candidates_) {
            const bool overlapsStation = std::any_of(stations_.begin(),stations_.end(),[&](const FormalStation& station) {
                return station.id != stove->id && footprint(station.bounds).overlaps(footprint(candidate));
            });
            if (!geometry::footprintFits(footprint(candidate),fixed) || overlapsStation ||
                !candidate.size.equals(stove->bounds.size)) {
                error = "流动炉灶候选位置重叠或越界";
                return false;
            }
            auto obstacles = fixed;
            obstacles.push_back(footprint(candidate));
            auto& reachable = reachableLayouts_.emplace_back(std::move(obstacles),point(spawn_));
            const bool allReachable = std::all_of(stations_.begin(),stations_.end(),[&](const FormalStation& station) {
                return reachable.reaches(footprint(station.id == stove->id ? candidate : station.bounds));
            });
            if (!allReachable || !reachable.connects(point(spawn_)) || !reachable.connects(point(*p2))) {
                error = "流动炉灶候选布局无法从两个出生点到达必要工位";
                return false;
            }
        }
    }
    debugNode_ = Node::create(); addChild(debugNode_, 100); debugNode_->setVisible(false);
    debugGeometry_ = Node::create(); debugNode_->addChild(debugGeometry_);
    refreshDebugGeometry();
    return true;
}

Color3B FormalMapView::spawnMarkerColor(bool second) {
    return second ? Color3B(29,78,146) : Color3B(146,63,19);
}

void FormalMapView::drawEditableObject(Node* parent, const game::editor::Object& object,
                                       bool compactSpawnMarkers) {
    using game::editor::ObjectKind;
    const auto& meta = game::editor::style(object.kind);
    const auto area = game::editor::bounds(object);
    const Vec2 center(area.x+area.w/2,area.y+area.h/2);
    const auto draw = [parent](const char* asset, Vec2 position, float width, float height, int z) {
        auto* sprite = Sprite::create(asset);
        sprite->getTexture()->setAliasTexParameters();
        sprite->setScaleX(width / sprite->getContentSize().width);
        sprite->setScaleY(height / sprite->getContentSize().height);
        sprite->setPosition(position);
        parent->addChild(sprite,z);
    };
    if (object.kind == ObjectKind::P1 || object.kind == ObjectKind::P2) {
        const bool second = object.kind == ObjectKind::P2;
        // 在同一出生格中为头像和标签分别留出上、下区域，贴边时也不跨格。
        const float avatarSize = area.w * 0.625F;
        draw(second ? "assets/characters/bear_brown_head.png" : "assets/characters/bear_cream_head.png",
             center + Vec2(0, area.h * 0.171875F), avatarSize, avatarSize, 3);
        const auto color = spawnMarkerColor(second);
        const auto markerCenter = center - Vec2(0, area.h * 0.328125F);
        if (compactSpawnMarkers) {
            // 单格在小窗缩到不足 22 像素时，改用与左栏按钮同色的标记。
            auto* badge = DrawNode::create();
            badge->drawSolidRect(markerCenter - Vec2(6,3), markerCenter + Vec2(6,3), Color4F(color));
            parent->addChild(badge, 4);
            return;
        }
        auto* marker = Label::createWithSystemFont(second ? "P2" : "P1", "Arial", 12);
        const float labelHeight = area.h * 0.28125F;
        marker->setScale(std::min(1.0F, labelHeight / marker->getContentSize().height));
        marker->setTextColor(Color4B(color));
        marker->setPosition(markerCenter);
        parent->addChild(marker, 4);
        return;
    }
    draw(meta.art, center, area.w, area.h, object.kind == ObjectKind::Floor ? 1 : 2);
    if (meta.ingredientArt) draw(meta.ingredientArt, center, area.w*.42F, area.h*.42F, 3);
}

void FormalMapView::load(const game::editor::EditableLevel& level) {
    using namespace game::editor;
    setContentSize({geometry::kitchenWidth,geometry::kitchenHeight});
    for (int y=0; y<rows; ++y) for (int x=0; x<columns; ++x) {
        auto* floor = Sprite::create("assets/selected/style_test/floor_wood_quiet.png");
        floor->getTexture()->setAliasTexParameters();
        floor->setScale(cell / floor->getContentSize().width);
        floor->setPosition({(x+.5F)*cell,(y+.5F)*cell});
        addChild(floor);
    }
    int stationId = 100;
    for (const auto& object : level.objects) {
        const auto& meta = style(object.kind);
        const auto area = bounds(object);
        const Rect rect(area.x,area.y,area.w,area.h);
        const auto center = spawnCenter(object);
        if (object.kind == ObjectKind::P1) spawn_ = {center.x,center.y};
        else if (object.kind == ObjectKind::P2) explicitP2_ = Vec2(center.x,center.y);
        else drawEditableObject(this,object);
        if (solid(object.kind)) obstacles_.push_back(rect);
        if (meta.station) {
            const Vec2 approach(center.x,area.y-12);
            stations_.push_back({++stationId,meta.station,meta.name,meta.ingredient,0,rect,approach});
        }
    }
    debugNode_ = Node::create(); addChild(debugNode_,100); debugNode_->setVisible(false);
    debugGeometry_ = Node::create(); debugNode_->addChild(debugGeometry_);
    refreshDebugGeometry();
}

bool FormalMapView::moveStation(int candidate, const std::vector<Vec2>& players) {
    const auto& reachable = reachableLayouts_[candidate];
    for (const auto& position : players)
        if (!reachable.connects(point(position))) return false;

    const auto& bounds = candidates_[candidate];
    const auto delta = bounds.origin - movingStation_->bounds.origin;
    movingStation_->bounds = bounds;
    movingStation_->interaction += delta;
    ++movingStation_->layoutRevision;
    obstacles_[movingObstacle_] = bounds;
    movingArt_->setPosition(movingArt_->getPosition() + delta);
    refreshDebugGeometry();
    return true;
}

void FormalMapView::refreshDebugGeometry() {
    debugGeometry_->removeAllChildren();
    auto* lines = DrawNode::create(); debugGeometry_->addChild(lines);
    for (const auto& area : obstacles_) lines->drawRect(area.origin, {area.getMaxX(), area.getMaxY()}, Color4F(1, 0.35F, 0.25F, 0.8F));
    for (const auto& station : stations_) {
        lines->drawCircle(station.interaction, 22, 0, 24, false, Color4F::GREEN);
        auto* label = Label::createWithSystemFont(std::to_string(station.id) + " " + station.type, "Arial", 11);
        label->setPosition(station.bounds.origin + Vec2(32, 32)); debugGeometry_->addChild(label);
    }
}

bool FormalMapView::canOccupy(const Vec2& position, float radius) const {
    Rect body(position.x-radius, position.y-radius, radius*2, radius*2);
    if (body.getMinX() < 0 || body.getMinY() < 0 || body.getMaxX() > 768 || body.getMaxY() > 512) return false;
    for (const auto& obstacle : obstacles_) if (body.intersectsRect(obstacle)) return false;
    return true;
}

const FormalStation* FormalMapView::targetAt(const Vec2& position) const {
    const FormalStation* best = nullptr; float distance = 42.0F * 42.0F;
    for (const auto& station : stations_) {
        const auto approach = approachFor(station,position);
        if (!approach) continue;
        const float d = approach->distanceSquared(position);
        // 相邻工位的可站立点可能等距；此时以 Tiled 交互点作次级判定，
        // 避免第二关装盘台 203 的交互点被左侧切菜板 201 抢走。
        const bool tied = best && std::abs(d - distance) < 0.01F;
        if (!best || d < distance - 0.01F ||
            (tied && station.interaction.distanceSquared(position) <
                         best->interaction.distanceSquared(position))) {
            best = &station; distance = d;
        }
    }
    return best;
}

std::optional<Vec2> FormalMapView::approachFor(const FormalStation& station, const Vec2& position) const {
    // 四边各取一个随玩家位置滑动的站位。Tiled 单点仅保留作兼容数据，不参与选择。
    const auto candidates = geometry::approaches(footprint(station.bounds),point(position));
    std::optional<Vec2> closest;
    float bestDistance = 42.0F * 42.0F;
    for (const auto& entry : candidates) {
        const Vec2 point(entry.x,entry.y);
        const float distance = point.distanceSquared(position);
        if (distance > bestDistance || !canOccupy(point,8)) continue;
        // 沿整条可行走线采样，阻止隔着实体墙、岛台或其他工位操作。
        bool blocked = false;
        for (int step=1; step<=12; ++step) {
            const auto probe = position + (point-position)*(step/12.0F);
            if (!canOccupy(probe,4)) { blocked=true; break; }
        }
        if (!blocked) { closest=point; bestDistance=distance; }
    }
    return closest;
}

const FormalStation* FormalMapView::hoveredAt(const Vec2& position) const {
    for (const auto& station : stations_) if (station.bounds.containsPoint(position)) return &station;
    return nullptr;
}

} // namespace restaurant::presentation
