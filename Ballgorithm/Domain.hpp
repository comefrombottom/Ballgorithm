#pragma once

# include <Siv3D.hpp>
# include "HashCache.hpp"

// Hover / Select 種別
enum class HoverType {
	Point,
	Edge,
	Group,
	StartCircle,
	GoalArea
};

inline void Formatter(FormatData& formatData, const HoverType& value)
{
	switch (value) {
	case HoverType::Point: formatData.string += U"Point"; break;
	case HoverType::Edge: formatData.string += U"Edge"; break;
	case HoverType::Group: formatData.string += U"Group"; break;
	case HoverType::StartCircle: formatData.string += U"StartCircle"; break;
	case HoverType::GoalArea: formatData.string += U"GoalArea"; break;
	default: formatData.string += U"Unknown"; break;
	}
}

struct HoverInfo {
	HoverType type;
	size_t id; // 点・線・StartCircle・GoalArea のインデックス
	bool operator==(const HoverInfo& other) const = default;
	friend void Formatter(FormatData& formatData, const HoverInfo& value)
	{
		formatData.string += U"({}, {})"_fmt(Format(value.type), value.id);
	}
};

// 選択対象の種類
enum class SelectType {
	Point,
	Group,
	StartCircle,
	GoalArea,
};

inline void Formatter(FormatData& formatData, const SelectType& value)
{
	switch (value) {
	case SelectType::Point: formatData.string += U"Point"; break;
	case SelectType::Group: formatData.string += U"Group"; break;
	case SelectType::StartCircle: formatData.string += U"StartCircle"; break;
	case SelectType::GoalArea: formatData.string += U"GoalArea"; break;
	default: formatData.string += U"Unknown"; break;
	}
}

struct SelectedID {
	SelectType type;
	size_t id;
	bool operator==(const SelectedID&) const = default;
	friend void Formatter(FormatData& formatData, const SelectedID& value)
	{
		formatData.string += U"({}, {})"_fmt(Format(value.type), value.id);
	}
};

namespace std {
	template<>
	struct hash<SelectedID>
	{
		size_t operator()(const SelectedID& v) const noexcept
		{
			return hash_values(v.type, v.id);
		}
	};
}

struct Group;

struct PointEdgeGroup {
	HashTable<size_t, Vec2> m_points;
	Array<std::array<size_t, 2>> m_edges;
	Array<struct Group> m_groups;

	friend void Formatter(FormatData& formatData, const PointEdgeGroup& value)
	{
		formatData.string += U"Points: ";
		formatData.string += Format(value.m_points);
		formatData.string += U", Edges: ";
		formatData.string += Format(value.m_edges);
		formatData.string += U", Groups: ";
		formatData.string += Format(value.m_groups);
	}
};

struct Group {
	HashCache<HashSet<size_t>> m_pointIds; // 点のID
	HashCache<Array<Group>> m_groups;

	void insert(const Group& group) { m_groups.get_mutable().push_back(group); }

	size_t size() const { return m_pointIds->size() + m_groups->size(); }

	size_t getBeginPointId() const {
		if (not m_pointIds->empty()) {
			return *m_pointIds->begin();
		}
		else if (not m_groups->empty()) {
			return (*m_groups->begin()).getBeginPointId();
		}
		throw std::runtime_error("Group is empty, no point ID available.");
	}

	bool containsPointRecursive(size_t pointId) const {
		if (m_pointIds->contains(pointId)) {
			return true;
		}
		for (const auto& g : *m_groups) {
			if (g.containsPointRecursive(pointId)) {
				return true;
			}
		}
		return false;
	}

	HashSet<size_t> getAllPointIds() const {
		HashSet<size_t> allPointIds = *m_pointIds;
		for (const auto& g : *m_groups) {
			auto subPointIds = g.getAllPointIds();
			allPointIds.merge(subPointIds);
		}
		return allPointIds;
	}

	bool operator==(const Group& other) const = default;

	friend void Formatter(FormatData& formatData, const Group& value)
	{
		formatData.string += U"Points: ";
		formatData.string += Format(value.m_pointIds);
		formatData.string += U", Groups: ";
		formatData.string += Format(value.m_groups);
	}
};

struct StartCircle { Circle circle; bool isLocked = false; };
struct GoalArea { RectF rect; bool isLocked = false; };

struct Edge {
	std::array<size_t, 2> ids; // 点のID
	bool isLocked = false;
	auto& operator[](this auto&& self, size_t i) { return self.ids[i]; }
	bool operator==(const Edge& other) const = default;
	friend void Formatter(FormatData& formatData, const Edge& value)
	{
		formatData.string += U"({}, {})"_fmt(value.ids[0], value.ids[1]);
	}
};
