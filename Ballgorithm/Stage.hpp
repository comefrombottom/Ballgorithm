#pragma once

# include <Siv3D.hpp>
# include "Debug.hpp"
# include "Domain.hpp"
# include "InputUtils.hpp"
# include "GeometryUtils.hpp"
# include "Query.hpp"
# include "SimpleWatch.hpp"

class Game;

class Stage {
public:
	HashTable<size_t, Vec2> m_points;
	size_t m_nextPointId = 0;
	Array<Edge> m_edges;

	HashSet<SelectedID> m_selectedIDs;
	HashTable<size_t, Group> m_groups;
	size_t m_nextGroupId = 0;
	Array<StartCircle> m_startCircles;
	Array<GoalArea> m_goalAreas;
	PointEdgeGroup m_clipboard;
	Optional<Vec2> m_lineCreateStart;
	Optional<Vec2> m_selectAreaStart;
	RectF m_homeButtonRect{ 20, 20, 50, 50 };
	RectF m_groupingButtonRect{ 140, 20, 100, 50 };
	RectF m_eraseButtonRect{ 260, 20, 100, 50 };
	RectF m_simulationStartButtonRect{ 380, 20, 100, 50 };
	bool m_isSimulationRunning = false;
	P2World m_world;
	Array<P2Body> m_linesInWorld;
	Array<Ball> m_startBallsInWorld;
	double m_simulationTimeAccumlate = 0.0;
	static constexpr double simulationTimeStep = 1.0 / 60.0;
	Optional<HoverInfo> m_hoveredInfo;
	Optional<Vec2> m_dragOffset;
	static constexpr double HOVER_THRESHOLD = 20.0;
	Camera2D m_camera{ Vec2(400, 300), 1.0, CameraControl::Wheel };
	SingleUseCursorPos m_cursorPos;
	SimpleWatch m_timeAfterMouseLDown;
	bool m_isFirstMouseLDown = false;
	Vec2 m_preMouseLDownPos{};
	Array<std::unique_ptr<IQuery>> m_queries;
	size_t m_currentQueryIndex = 0;

	Stage();

	void addLine(const Line& line, bool isLocked = false);
	void createGroup(const Group& group);
	void createGroupFromSelectedPoints();
	void ungroup(size_t groupId);
	Vec2 getBeginPointOfGroup(const Group& group) const;
	Optional<Vec2> getBeginPointOfSelectedObjects() const;
	Optional<size_t> findTopGroup(size_t pointId) const;
	bool isHoveredPoint(const Optional<HoverInfo>& hoverInfo, size_t pointId) const;
	bool isSelectedPoint(size_t pointId) const;
	bool isSelectedStartCircle(size_t index) const;
	bool isSelectedGoalArea(size_t index) const;
	int32 getOneGridLength() const;
	int32 getDrawOneGridLength() const;
	void clearSelection();
	Group mapGroupIDs(const Group& group, const HashTable<size_t, size_t>& idMapping) const;
	PointEdgeGroup copySelectedObjects();
	void deltaMoveGroup(const Group& group, const Vec2& deltaMove);
	void eraseSelectedPoints();
	void selectObjectsByPoints(const HashSet<size_t>& pointIds);
	void selectObjectsInArea(const RectF& area);
	void updateHoverInfo();
	void updateDragObject();
	void updateLineCreateMode(bool isDoubleClicked);
	void updateSelectArea();
	void startSimulation();
	bool checkSimulationResult() const;
	void endSimulation();
	void update(Game& game, double dt = Scene::DeltaTime());
	void draw() const;
};
