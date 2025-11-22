# include "Stage.hpp"
# include "Query.hpp"
# include "Game.hpp"

Stage::Stage()
{
	m_startCircles.push_back({ Circle{ 100,100,20 },true });

	// サンプルのゴールエリア
	m_goalAreas.push_back({ RectF{ 600, 300, 60, 40 } ,true });
	m_goalAreas.push_back({ RectF{ 600, 400, 60, 40 } ,true });

	addLine({ {600, 400}, {600, 440} }, true);
	addLine({ {600, 440}, {660, 440} }, true);
	addLine({ {660, 440}, {660, 400} }, true);

	addLine({ {600, 300}, {600, 340} }, true);
	addLine({ {600, 340}, {660, 340} }, true);
	addLine({ {660, 340}, {660, 300} }, true);

	auto query1 = std::make_unique<SampleQuery>(
		Array<Optional<StartBallState>>{ StartBallState{ 10.0, 0} },
		Array<Optional<size_t>>{ none, 0 }
	);

	auto query2 = std::make_unique<SampleQuery>(
		Array<Optional<StartBallState>>{ StartBallState{ 20.0, 1 } },
		Array<Optional<size_t>>{ 1, none }
	);

	m_queries.push_back(std::move(query1));
	m_queries.push_back(std::move(query2));
}

void Stage::addLine(const Line& line, bool isLocked)
{
	size_t id1 = m_nextPointId++;
	size_t id2 = m_nextPointId++;
	m_points[id1] = line.begin;
	m_points[id2] = line.end;
	m_edges.push_back(Edge{ { id1, id2 },isLocked });
}

void Stage::createGroup(const Group& group)
{
	if (group.size() >= 2) {
		size_t newGroupId = m_nextGroupId++;
		m_groups[newGroupId] = group;
		m_selectedIDs.clear();
		m_selectedIDs.insert(SelectedID{ SelectType::Group, newGroupId });
	}
}

void Stage::createGroupFromSelectedPoints()
{
	Group newGroup;
	HashSet<size_t> addPointIds;
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::Point) {
			addPointIds.insert(s.id);
		}
		else if (s.type == SelectType::Group) {
			newGroup.insert(m_groups.at(s.id));
			m_groups.erase(s.id);
		}
	}
	auto& mut_points = newGroup.m_pointIds.get_mutable();
	for (auto& edge : m_edges) {
		if (addPointIds.contains(edge[0]) and addPointIds.contains(edge[1])) {
			mut_points.insert(edge[0]);
			mut_points.insert(edge[1]);
		}
	}
	createGroup(newGroup);
}

void Stage::ungroup(size_t groupId)
{
	const auto& group = m_groups.at(groupId);
	for (const auto& g : *group.m_groups) {
		size_t newGroupId = m_nextGroupId++;
		m_groups[newGroupId] = g;
	}
	m_groups.erase(groupId);
}

Vec2 Stage::getBeginPointOfGroup(const Group& group) const
{
	return m_points.at(group.getBeginPointId());
}

Optional<Vec2> Stage::getBeginPointOfSelectedObjects() const
{
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::Point) {
			return m_points.at(s.id);
		}
	}
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::Group) {
			return getBeginPointOfGroup(m_groups.at(s.id));
		}
	}
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::StartCircle) {
			return m_startCircles[s.id].circle.center;
		}
	}
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::GoalArea) {
			return m_goalAreas[s.id].rect.pos;
		}
	}
	return none;
}

Optional<size_t> Stage::findTopGroup(size_t pointId) const
{
	for (const auto& [groupId, group] : m_groups) {
		if (group.containsPointRecursive(pointId)) {
			return groupId;
		}
	}
	return none;
}

bool Stage::isHoveredPoint(const Optional<HoverInfo>& hoverInfo, size_t pointId) const
{
	if (not hoverInfo) return false;
	if (hoverInfo->type == HoverType::Point and hoverInfo->id == pointId) return true;
	if (hoverInfo->type == HoverType::Group) return m_groups.at(hoverInfo->id).containsPointRecursive(pointId);
	if (hoverInfo->type == HoverType::Edge) {
		auto& edge = m_edges.at(hoverInfo->id);
		for (auto pid : edge.ids) {
			if (auto topGroupId = findTopGroup(pid)) {
				if (m_groups.at(*topGroupId).containsPointRecursive(pointId)) return true;
			}
			else if (pid == pointId) {
				return true;
			}
		}
	}
	return false;
}

bool Stage::isSelectedPoint(size_t pointId) const
{
	if (m_selectedIDs.contains(SelectedID{ SelectType::Point, pointId })) return true;
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::Group) {
			if (m_groups.at(s.id).containsPointRecursive(pointId)) return true;
		}
	}
	return false;
}

bool Stage::isSelectedStartCircle(size_t index) const { return m_selectedIDs.contains(SelectedID{ SelectType::StartCircle, index }); }
bool Stage::isSelectedGoalArea(size_t index) const { return m_selectedIDs.contains(SelectedID{ SelectType::GoalArea, index }); }

int32 Stage::getOneGridLength() const { return static_cast<int32>(Clamp(Math::Exp2(Round(Math::Log2(4.0 / Graphics2D::GetMaxScaling()))), 1.0, 4.0)) * 5; }
int32 Stage::getDrawOneGridLength() const { return static_cast<int32>(Clamp(Math::Exp2(Round(Math::Log2(4.0 / Graphics2D::GetMaxScaling()))), 1.0, 16.0)) * 5; }

void Stage::clearSelection() { m_selectedIDs.clear(); }

Group Stage::mapGroupIDs(const Group& group, const HashTable<size_t, size_t>& idMapping) const
{
	Group newGroup;
	for (auto pointId : *group.m_pointIds) {
		newGroup.m_pointIds.get_mutable().insert(idMapping.at(pointId));
	}
	for (const auto& subGroup : *group.m_groups) {
		newGroup.insert(mapGroupIDs(subGroup, idMapping));
	}
	return newGroup;
}

PointEdgeGroup Stage::copySelectedObjects()
{
	PointEdgeGroup result;
	HashSet<size_t> allSelectedPointIds;
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::Point) allSelectedPointIds.insert(s.id);
		else if (s.type == SelectType::Group) allSelectedPointIds.merge(m_groups.at(s.id).getAllPointIds());
	}
	for (const auto& edge : m_edges) {
		if (allSelectedPointIds.contains(edge[0]) or allSelectedPointIds.contains(edge[1])) {
			result.m_points[edge[0]] = m_points.at(edge[0]);
			result.m_points[edge[1]] = m_points.at(edge[1]);
			result.m_edges.push_back(edge.ids);
		}
	}
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::Group) {
			const auto& group = m_groups.at(s.id);
			result.m_groups.push_back(group);
		}
	}
	return result;
}

void Stage::deltaMoveGroup(const Group& group, const Vec2& deltaMove)
{
	auto allPointIds = group.getAllPointIds();
	for (auto pointId : allPointIds) {
		m_points[pointId] += deltaMove;
	}
}

void Stage::eraseSelectedPoints() {
	HashSet<size_t> pointsToErase;
	for (const auto& s : m_selectedIDs) {
		if (s.type == SelectType::Point) pointsToErase.insert(s.id);
		else if (s.type == SelectType::Group) {
			auto groupPointIds = m_groups.at(s.id).getAllPointIds();
			for (auto pid : groupPointIds) pointsToErase.insert(pid);
			m_groups.erase(s.id);
		}
	}
	Array<size_t> edgesToErase;
	for (size_t i = 0; i < m_edges.size(); ++i) {
		const auto& edge = m_edges[i];
		if (pointsToErase.contains(edge[0]) or pointsToErase.contains(edge[1])) {
			edgesToErase.push_back(i);
			pointsToErase.insert(edge[0]);
			pointsToErase.insert(edge[1]);
		}
	}
	for (auto it = edgesToErase.rbegin(); it != edgesToErase.rend(); ++it) {
		m_edges.remove_at(*it);
	}
	for (auto pointId : pointsToErase) {
		m_points.erase(pointId);
	}
	clearSelection();
}

void Stage::selectObjectsByPoints(const HashSet<size_t>& pointIds)
{
	HashSet<size_t> group_candidates;
	for (auto pointId : pointIds) {
		if (auto topGroupId = findTopGroup(pointId)) group_candidates.insert(*topGroupId);
		else m_selectedIDs.insert(SelectedID{ SelectType::Point, pointId });
	}
	for (const auto& groupId : group_candidates) {
		const auto& group = m_groups.at(groupId);
		bool allMembersSelected = true;
		auto allPointIdsInGroup = group.getAllPointIds();
		for (auto& memberId : allPointIdsInGroup) {
			if (not pointIds.contains(memberId)) { allMembersSelected = false; break; }
		}
		if (allMembersSelected) m_selectedIDs.insert(SelectedID{ SelectType::Group, groupId });
	}
}

void Stage::selectObjectsInArea(const RectF& area)
{
	Array<size_t> areaPointIds;
	Array<size_t> areaStartCircleIds;
	Array<size_t> areaGoalAreaIds;
	HashSet<size_t> group_candidates;

	for (const auto& edge : m_edges) {
		if (edge.isLocked) continue;
		for (auto pid : edge.ids) {
			if (area.intersects(m_points.at(pid))) {
				if (auto topGroupId = findTopGroup(pid)) group_candidates.insert(*topGroupId);
				else areaPointIds.push_back(pid);
			}
		}
	}
	for (size_t i = 0; i < m_startCircles.size(); ++i) {
		if (m_startCircles[i].isLocked) continue;
		if (area.intersects(m_startCircles[i].circle.center)) areaStartCircleIds.push_back(i);
	}
	for (size_t i = 0; i < m_goalAreas.size(); ++i) {
		if (m_goalAreas[i].isLocked) continue;
		if (area.intersects(m_goalAreas[i].rect.center())) areaGoalAreaIds.push_back(i);
	}
	Array<size_t> areaGroupIds;
	for (const auto& groupId : group_candidates) {
		const auto& group = m_groups.at(groupId);
		bool allMembersInArea = true;
		auto allPointIdsInGroup = group.getAllPointIds();
		for (auto& memberId : allPointIdsInGroup) {
			if (not area.contains(m_points.at(memberId))) { allMembersInArea = false; break; }
		}
		if (allMembersInArea) areaGroupIds.push_back(groupId);
	}
	if (KeyShift.pressed()) {
		bool allSelected = true;
		for (auto& id : areaPointIds) allSelected &= m_selectedIDs.contains(SelectedID{ SelectType::Point, id });
		for (auto& id : areaGroupIds) allSelected &= m_selectedIDs.contains(SelectedID{ SelectType::Group, id });
		for (auto& id : areaStartCircleIds) allSelected &= m_selectedIDs.contains(SelectedID{ SelectType::StartCircle, id });
		for (auto& id : areaGoalAreaIds) allSelected &= m_selectedIDs.contains(SelectedID{ SelectType::GoalArea, id });
		if (allSelected) {
			for (auto& id : areaPointIds) m_selectedIDs.erase(SelectedID{ SelectType::Point, id });
			for (auto& id : areaGroupIds) m_selectedIDs.erase(SelectedID{ SelectType::Group, id });
			for (auto& id : areaStartCircleIds) m_selectedIDs.erase(SelectedID{ SelectType::StartCircle, id });
			for (auto& id : areaGoalAreaIds) m_selectedIDs.erase(SelectedID{ SelectType::GoalArea, id });
		}
		else {
			for (auto& id : areaPointIds) m_selectedIDs.insert(SelectedID{ SelectType::Point, id });
			for (auto& id : areaGroupIds) m_selectedIDs.insert(SelectedID{ SelectType::Group, id });
			for (auto& id : areaStartCircleIds) m_selectedIDs.insert(SelectedID{ SelectType::StartCircle, id });
			for (auto& id : areaGoalAreaIds) m_selectedIDs.insert(SelectedID{ SelectType::GoalArea, id });
		}
	}
	else {
		m_selectedIDs.clear();
		for (auto& id : areaPointIds) m_selectedIDs.insert(SelectedID{ SelectType::Point, id });
		for (auto& id : areaGroupIds) m_selectedIDs.insert(SelectedID{ SelectType::Group, id });
		for (auto& id : areaStartCircleIds) m_selectedIDs.insert(SelectedID{ SelectType::StartCircle, id });
		for (auto& id : areaGoalAreaIds) m_selectedIDs.insert(SelectedID{ SelectType::GoalArea, id });
	}
}

void Stage::updateHoverInfo()
{
	m_hoveredInfo.reset();
	if (not m_cursorPos) return;
	for (auto [i, c] : ReverseIndexed(m_startCircles)) {
		if (c.isLocked) continue;
		if (m_cursorPos.eval_use([&](Vec2 pos) { return c.circle.contains(pos); })) {
			m_hoveredInfo = HoverInfo{ HoverType::StartCircle, i };
			return;
		}
	}
	for (auto [i, r] : ReverseIndexed(m_goalAreas)) {
		if (r.isLocked) continue;
		if (m_cursorPos.eval_use([&](Vec2 pos) { return r.rect.contains(pos); })) {
			m_hoveredInfo = HoverInfo{ HoverType::GoalArea, i };
			return;
		}
	}
	for (auto [i, edge] : ReverseIndexed(m_edges)) {
		if (edge.isLocked) continue;
		const Vec2& p1 = m_points.at(edge[0]);
		const Vec2& p2 = m_points.at(edge[1]);
		for (auto point_id : edge.ids | std::views::reverse) {
			const Vec2& point_pos = m_points.at(point_id);
			if ((point_pos - m_cursorPos.value()).length() <= HOVER_THRESHOLD) {
				m_cursorPos.reset();
				if (auto topGroupId = findTopGroup(point_id)) m_hoveredInfo = HoverInfo{ HoverType::Group, *topGroupId };
				else m_hoveredInfo = HoverInfo{ HoverType::Point, point_id };
				return;
			}
		}
		Line line(p1, p2);
		double distance = Geometry2D::Distance(m_cursorPos.value(), line);
		if (distance <= HOVER_THRESHOLD) {
			m_cursorPos.reset();
			m_hoveredInfo = HoverInfo{ HoverType::Edge, i };
			return;
		}
	}
}

void Stage::updateDragObject()
{
	if (MouseL.down()) {
		if (m_hoveredInfo) {
			if (m_hoveredInfo->type == HoverType::StartCircle) {
				SelectedID sid{ SelectType::StartCircle, m_hoveredInfo->id };
				if (KeyShift.pressed()) {
					if (m_selectedIDs.contains(sid)) m_selectedIDs.erase(sid); else m_selectedIDs.insert(sid);
				}
				else if (not m_selectedIDs.contains(sid)) {
					m_selectedIDs.clear();
					m_selectedIDs.insert(sid);
				}
				if (auto pos = getBeginPointOfSelectedObjects()) { m_dragOffset = *pos - Cursor::PosF(); m_cursorPos.caught(); }
			}
			else if (m_hoveredInfo->type == HoverType::GoalArea) {
				SelectedID sid{ SelectType::GoalArea, m_hoveredInfo->id };
				if (KeyShift.pressed()) { if (m_selectedIDs.contains(sid)) m_selectedIDs.erase(sid); else m_selectedIDs.insert(sid); }
				else if (not m_selectedIDs.contains(sid)) { m_selectedIDs.clear(); m_selectedIDs.insert(sid); }
				if (auto pos = getBeginPointOfSelectedObjects()) { m_dragOffset = *pos - Cursor::PosF(); m_cursorPos.caught(); }
			}
			else if (m_hoveredInfo->type == HoverType::Point) {
				{
					Array<Edge> edgesToMove;
					Array<size_t> indicesToRemove;
					for (size_t i = 0; i < m_edges.size(); ++i) {
						const auto& edge = m_edges[i];
						if (edge[0] == m_hoveredInfo->id || edge[1] == m_hoveredInfo->id) { edgesToMove.push_back(edge); indicesToRemove.push_back(i); }
					}
					for (auto it = indicesToRemove.rbegin(); it != indicesToRemove.rend(); ++it) { m_edges.remove_at(*it); }
					m_edges.append(edgesToMove);
				}
				auto& edge = m_edges.back();
				if (edge[0] == m_hoveredInfo->id) { std::swap(edge[0], edge[1]); }
				size_t pointId = m_hoveredInfo->id;
				SelectedID sid{ SelectType::Point, pointId };
				if (KeyShift.pressed()) { if (m_selectedIDs.contains(sid)) m_selectedIDs.erase(sid); else m_selectedIDs.insert(sid); }
				else if (not m_selectedIDs.contains(sid)) { m_selectedIDs.clear(); m_selectedIDs.insert(sid); }
				else {
					size_t a = edge[0], b = edge[1];
					bool groupsSelected = std::any_of(m_selectedIDs.begin(), m_selectedIDs.end(), [&](const SelectedID& s){ return s.type == SelectType::Group; });
					size_t selectedPointCount = 0; for (const auto& s : m_selectedIDs) if (s.type == SelectType::Point) ++selectedPointCount;
					if (!groupsSelected && selectedPointCount == 2 && m_selectedIDs.contains(SelectedID{ SelectType::Point, a }) && m_selectedIDs.contains(SelectedID{ SelectType::Point, b })) {
						m_selectedIDs.clear(); m_selectedIDs.insert(sid);
					}
				}
				if (auto pos = getBeginPointOfSelectedObjects()) { m_dragOffset = *pos - Cursor::PosF(); m_cursorPos.caught(); }
			}
			else if (m_hoveredInfo->type == HoverType::Edge) {
				if (m_hoveredInfo->id != m_edges.size() - 1) { auto edge = m_edges[m_hoveredInfo->id]; m_edges.remove_at(m_hoveredInfo->id); m_edges.push_back(edge); }
				auto& edge = m_edges.back();
				Array<size_t> insertPointIds; Array<size_t> insertGroupIds;
				for (auto point_id : edge.ids) {
					if (auto topGroup = findTopGroup(point_id)) { if (not insertGroupIds.contains(*topGroup)) insertGroupIds.push_back(*topGroup); }
					else { if (not insertPointIds.contains(point_id)) insertPointIds.push_back(point_id); }
				}
				bool allSelected = true;
				for (const auto& id : insertPointIds) allSelected &= m_selectedIDs.contains(SelectedID{ SelectType::Point, id });
				for (const auto& id : insertGroupIds) allSelected &= m_selectedIDs.contains(SelectedID{ SelectType::Group, id });
				if (KeyShift.pressed()) {
					if (allSelected) { for (const auto& id : insertPointIds) { m_selectedIDs.erase(SelectedID{ SelectType::Point, id }); } for (const auto& id : insertGroupIds) { m_selectedIDs.erase(SelectedID{ SelectType::Group, id }); } }
					else { for (const auto& id : insertPointIds) { m_selectedIDs.insert(SelectedID{ SelectType::Point, id }); } for (const auto& id : insertGroupIds) { m_selectedIDs.insert(SelectedID{ SelectType::Group, id }); } }
				}
				else if (not allSelected) { m_selectedIDs.clear(); for (const auto& id : insertPointIds) { m_selectedIDs.insert(SelectedID{ SelectType::Point, id }); } for (const auto& id : insertGroupIds) { m_selectedIDs.insert(SelectedID{ SelectType::Group, id }); } }
				if (auto pos = getBeginPointOfSelectedObjects()) { m_dragOffset = *pos - Cursor::PosF(); m_cursorPos.caught(); }
			}
			else if (m_hoveredInfo->type == HoverType::Group) {
				size_t groupId = m_hoveredInfo->id; SelectedID sid{ SelectType::Group, groupId };
				if (KeyShift.pressed()) { if (m_selectedIDs.contains(sid)) m_selectedIDs.erase(sid); else m_selectedIDs.insert(sid); }
				else if (not m_selectedIDs.contains(sid)) { m_selectedIDs.clear(); m_selectedIDs.insert(sid); }
				if (auto pos = getBeginPointOfSelectedObjects()) { m_dragOffset = *pos - Cursor::PosF(); m_cursorPos.caught(); }
			}
		}
	}
	if (m_dragOffset) {
		m_cursorPos.reset();
		Vec2 targetPos = Cursor::PosF() + *m_dragOffset;
		targetPos = Snap(targetPos, getOneGridLength());
		if (auto beginPos = getBeginPointOfSelectedObjects()) {
			Vec2 deltaMove = targetPos - *beginPos;
			for (const auto& s : m_selectedIDs) { if (s.type == SelectType::Point) { m_points[s.id] += deltaMove; } }
			for (const auto& s : m_selectedIDs) { if (s.type == SelectType::Group) { deltaMoveGroup(m_groups.at(s.id), deltaMove); } }
			for (const auto& s : m_selectedIDs) { if (s.type == SelectType::StartCircle) { m_startCircles[s.id].circle.center += deltaMove; } }
			for (const auto& s : m_selectedIDs) { if (s.type == SelectType::GoalArea) { m_goalAreas[s.id].rect.pos += deltaMove; } }
		}
		Cursor::RequestStyle(CursorStyle::ResizeAll);
	}
	if (MouseL.up() && m_dragOffset) { m_dragOffset.reset(); m_cursorPos.release(); }
}

void Stage::updateLineCreateMode(bool isDoubleClicked)
{
	if (isDoubleClicked and m_cursorPos) { clearSelection(); m_lineCreateStart = Snap(*m_cursorPos, getOneGridLength()); m_cursorPos.caught(); return; }
	if (m_lineCreateStart) {
		if ((MouseL.up()  and m_timeAfterMouseLDown.elapsed() > 0.2s) or MouseL.down()) {
			Line line(m_lineCreateStart.value(), Snap(Cursor::PosF(), getOneGridLength()));
			if (line.length() >= 5.0) {
				addLine(line);
				auto& edge = m_edges.back();
				clearSelection();
				m_selectedIDs.insert(SelectedID{ SelectType::Point, edge[0] });
				m_selectedIDs.insert(SelectedID{ SelectType::Point, edge[1] });
			}
			m_lineCreateStart.reset();
			m_cursorPos.release();
		}
	}
}

void Stage::updateSelectArea() {
	if (MouseL.down() and m_cursorPos) { m_selectAreaStart = *m_cursorPos; m_cursorPos.caught(); }
	if (MouseL.up() and m_selectAreaStart) {
		Vec2 tl = Math::Min(m_selectAreaStart.value(), Cursor::PosF());
		Vec2 br = Math::Max(m_selectAreaStart.value(), Cursor::PosF());
		RectF area = RectF{ tl, br - tl };
		selectObjectsInArea(area);
		m_selectAreaStart.reset();
		m_cursorPos.release();
	}
}

void Stage::startSimulation()
{
	m_isSimulationRunning = true;
	m_world = P2World{ 980 };
	m_linesInWorld.clear();
	m_startBallsInWorld.clear();
	for (const auto& edge : m_edges) {
		const Vec2& p1 = m_points.at(edge[0]);
		const Vec2& p2 = m_points.at(edge[1]);
		auto lineBody = createLine(m_world, P2Static, Line(p1, p2));
		m_linesInWorld.push_back(lineBody);
	}
	auto& query = m_queries[m_currentQueryIndex];
	query->startSimulation(*this);
}

bool Stage::checkSimulationResult() const
{
	return m_queries[m_currentQueryIndex]->checkSimulationResult(*this);
}

void Stage::endSimulation()
{
	m_isSimulationRunning = false;
	m_linesInWorld.clear();
	m_startBallsInWorld.clear();
}

void Stage::update(Game& game, double dt)
{
	// ダブルクリック検出
	bool isDoubleClicked = false;
	if (MouseL.down()) {
		Vec2 cursorPos = Cursor::PosF();
		if (m_isFirstMouseLDown and m_timeAfterMouseLDown.elapsed() < 0.3s and (cursorPos - m_preMouseLDownPos).length() < 5) {
			isDoubleClicked = true;
			m_isFirstMouseLDown = false;
		}
		else {
			m_isFirstMouseLDown = true;
		}
		m_timeAfterMouseLDown.restart();
		m_preMouseLDownPos = cursorPos;
	}
	// カメラ移動
	if (MouseR.pressed()) {
		auto cameraTf = m_camera.createTransformer();
		Vec2 pos = m_camera.getCenter() - Cursor::DeltaF();
		m_camera.setTargetCenter(pos);
		m_camera.setCenter(pos);
	}
	m_camera.update(dt);
	m_cursorPos.init();
	// Ctrl+C / Ctrl+V でコピー＆ペースト
	if (KeyControl.pressed() and KeyC.down()) { m_clipboard = copySelectedObjects(); }
	if (KeyControl.pressed() and KeyV.down()) {
		HashSet<size_t> newSelectedPointIds;
		HashTable<size_t, size_t> pointIdMapping;
		for (auto& [oldPointId, pos] : m_clipboard.m_points) {
			size_t newPointId = m_nextPointId++;
			pointIdMapping[oldPointId] = newPointId;
			pos += Vec2(20, 20);
			m_points[newPointId] = pos;
			newSelectedPointIds.insert(newPointId);
		}
		for (const auto& edge : m_clipboard.m_edges) {
			Edge newEdge = { { pointIdMapping.at(edge[0]), pointIdMapping.at(edge[1]) } };
			m_edges.push_back(newEdge);
		}
		for (const auto& group : m_clipboard.m_groups) { createGroup(mapGroupIDs(group, pointIdMapping)); }
		clearSelection();
		selectObjectsByPoints(newSelectedPointIds);
	}
	// Home ボタン
	if (m_cursorPos.intersects_use(m_homeButtonRect)) {
		if (MouseL.down()) { game.exitStage(); }
		Cursor::RequestStyle(CursorStyle::Hand);
	}
	// Grouping ボタン
	if (m_cursorPos.intersects_use(m_groupingButtonRect)) {
		if (MouseL.down()) {
			size_t selPointCount = 0, selGroupCount = 0;
			for (const auto& s : m_selectedIDs) {
				if (s.type == SelectType::Point) ++selPointCount;
				else if (s.type == SelectType::Group) ++selGroupCount;
			}
			if (selPointCount + selGroupCount >= 2) { createGroupFromSelectedPoints(); }
			else {
				if (m_selectedIDs.size() == 1 and m_selectedIDs.begin()->type == SelectType::Group) {
					size_t onlySelectedGroupId = m_selectedIDs.begin()->id;
					auto& group = m_groups.at(onlySelectedGroupId);
					for (auto& subGroup : *group.m_groups) { size_t newGroupId = m_nextGroupId++; m_groups[newGroupId] = subGroup; }
					m_groups.erase(onlySelectedGroupId);
					m_selectedIDs.clear();
				}
			}
		}
		Cursor::RequestStyle(CursorStyle::Hand);
	}
	// Erase ボタン
	if (m_cursorPos.intersects_use(m_eraseButtonRect)) {
		if (MouseL.down()) { eraseSelectedPoints(); }
		Cursor::RequestStyle(CursorStyle::Hand);
	}
	if (KeyBackspace.down() or KeyDelete.down()) { eraseSelectedPoints(); }
	// simulation start ボタン
	if (m_cursorPos.intersects_use(m_simulationStartButtonRect)) {
		if (MouseL.down()) {
			if (m_isSimulationRunning) { endSimulation(); }
			else {
				clearSelection();
				m_currentQueryIndex = 0;
				startSimulation();
				Console << U"Simulation Start!";
			}
		}
		Cursor::RequestStyle(CursorStyle::Hand);
	}
	if (m_isSimulationRunning) {
		for (auto& c : m_startBallsInWorld) { if (c.body.getPos().y > 10000) { c.body.setAwake(false); } }
		bool allAsleep = true;
		for (const auto& c : m_startBallsInWorld) { allAsleep &= (not c.body.isAwake()); }
		if (allAsleep) {
			bool isSuccess = checkSimulationResult();
			if (isSuccess) { Console << U"Simulation Success!"; }
			else { Console << U"Simulation Failed."; }
			endSimulation();
			++m_currentQueryIndex;
			if (m_currentQueryIndex >= m_queries.size()) { m_currentQueryIndex = 0; }
			else { startSimulation(); }
		}
	}
	{
		auto cameraTf = m_camera.createTransformer();
		if (m_isSimulationRunning) {
			for (m_simulationTimeAccumlate += dt; m_simulationTimeAccumlate >= simulationTimeStep; m_simulationTimeAccumlate -= simulationTimeStep) {
				m_world.update(simulationTimeStep);
			}
		}
		if (not m_isSimulationRunning) {
			updateLineCreateMode(isDoubleClicked);
			updateHoverInfo();
			updateDragObject();
			updateSelectArea();
		}
	}
	PrintDebug(m_lineCreateStart);
	PrintDebug(m_hoveredInfo);
	PrintDebug(m_clipboard);
	PrintDebug(m_selectedIDs);
	PrintDebug(m_groups);
	PrintDebug(m_edges);
	PrintDebug(m_points.size());
}

void Stage::draw() const
{
	{
		auto cameraTf = m_camera.createTransformer();
		// grid 点を描画
		{
			PrintDebug(Graphics2D::GetMaxScaling());
			int32 oneGridLength = getDrawOneGridLength();
			PrintDebug(oneGridLength);
			Point tl = Floor(m_camera.getRegion().tl() / oneGridLength).asPoint();
			Point br = Ceil(m_camera.getRegion().br() / oneGridLength).asPoint();
			for (const auto& p : step(tl, br - tl + Point::One())) {
				RectF(Arg::center = p * oneGridLength, 1.0 / Graphics2D::GetMaxScaling()).draw(ColorF(0.3));
			}
		}
		// simulation
		if (m_isSimulationRunning) {
			for (const auto& ball : m_startBallsInWorld) { ball.body.draw(Palette::Orange); }
			for (const auto& body : m_linesInWorld) { body.draw(Palette::Gray); }
		}
		// ゴールエリアの描画
		for (size_t i = 0; i < m_goalAreas.size(); ++i) {
			const auto& r = m_goalAreas[i];
			ColorF color = ColorF(0.2, 0.6, 0.2, 0.5);
			if (isSelectedGoalArea(i)) { color = ColorF(0.2, 0.6, 1.0, 0.6); }
			else if (m_hoveredInfo && m_hoveredInfo->type == HoverType::GoalArea && m_hoveredInfo->id == i) { color = ColorF(1.0, 0.6, 0.2, 0.6); }
			r.rect.draw(color);
		}
		// スタートサークルの描画
		for (size_t i = 0; i < m_startCircles.size(); ++i) {
			const auto& c = m_startCircles[i];
			ColorF color = ColorF(0.2, 0.6, 0.2, 0.5);
			if (isSelectedStartCircle(i)) { color = ColorF(0.2, 0.6, 1.0, 0.6); }
			else if (m_hoveredInfo && m_hoveredInfo->type == HoverType::StartCircle && m_hoveredInfo->id == i) { color = ColorF(1.0, 0.6, 0.2, 0.6); }
			c.circle.draw(color);
		}
		if (not m_isSimulationRunning) {
			for (size_t i = 0; i < m_edges.size(); ++i) {
				const auto& edge = m_edges[i];
				const Vec2& p1 = m_points.at(edge[0]);
				const Vec2& p2 = m_points.at(edge[1]);
				ColorF lineColor = Palette::Gray;
				if (m_hoveredInfo && (m_hoveredInfo.value() == HoverInfo{ HoverType::Edge, i })) { lineColor = Palette::Orange; }
				Line(p1, p2).draw(2.0 / Graphics2D::GetMaxScaling(), lineColor);
				for (auto j : step(2)) {
					size_t pointId = edge[j];
					size_t otherPointId = edge[1 - j];
					Vec2 pointPos = m_points.at(pointId);
					ColorF pointColor = Palette::Gray;
					if (isSelectedPoint(pointId)) {
						pointColor = Palette::Blue;
						if (std::none_of(m_selectedIDs.begin(), m_selectedIDs.end(), [&](const SelectedID& s) { return s.type == SelectType::Group; })
							&& std::count_if(m_selectedIDs.begin(), m_selectedIDs.end(), [&](const SelectedID& s) { return s.type == SelectType::Point; }) == 1) {
							Vec2 otherPointPos = m_points.at(otherPointId);
							Vec2 direction = (pointPos - otherPointPos);
							if ((direction - Floor(direction)).isZero()) {
								Point direction_int = Floor(direction).asPoint();
								bool right = (pointPos.x >= otherPointPos.x);
								if (right) { FontAsset(U"Regular")(U"{}/{}"_fmt(direction_int.x, direction_int.y)).drawBase(15, Arg::left = pointPos + Vec2(20, -20), Palette::White); }
								else { FontAsset(U"Regular")(U"{}/{}"_fmt(direction_int.x, direction_int.y)).drawBase(15, Arg::right = pointPos + Vec2(-20, -20), Palette::White); }
							}
						}
					}
					else if (isHoveredPoint(m_hoveredInfo, pointId)) { pointColor = Palette::Orange; }
					if (not edge.isLocked) { Circle(pointPos, 15.0).drawFrame(2.0 / Graphics2D::GetMaxScaling(), pointColor); }
				}
			}
			if (m_lineCreateStart) {
				Vec2 start = m_lineCreateStart.value();
				Vec2 end = Snap(Cursor::PosF(), getOneGridLength());
				Line(start, end).draw(2.0 / Graphics2D::GetMaxScaling(), Palette::Lightgray);
				Circle(start, 15.0).drawFrame(2.0 / Graphics2D::GetMaxScaling(), Palette::Lightgray);
				Circle(end, 15.0).drawFrame(2.0 / Graphics2D::GetMaxScaling(), Palette::Lightgray);
				Vec2 direction = (end - start);
				if ((direction - Floor(direction)).isZero()) {
					Point direction_int = Floor(direction).asPoint();
					bool right = (end.x >= start.x);
					if (right) { FontAsset(U"Regular")(U"{}/{}"_fmt(direction_int.x, direction_int.y)).drawBase(15, Arg::left = end + Vec2(20, -20), Palette::White); }
					else { FontAsset(U"Regular")(U"{}/{}"_fmt(direction_int.x, direction_int.y)).drawBase(15, Arg::right = end + Vec2(-20, -20), Palette::White); }
				}
			}
			if (m_selectAreaStart) {
				Vec2 tl = Math::Min(m_selectAreaStart.value(), Cursor::PosF());
				Vec2 br = Math::Max(m_selectAreaStart.value(), Cursor::PosF());
				RectF area = RectF{ tl,br - tl };
				area.draw(ColorF(0.7, 0.2));
				area.drawFrame(2 / Graphics2D::GetMaxScaling(), ColorF(0.7, 0.5));
			}
		}
	}
	m_simulationStartButtonRect.draw(Palette::Lightgreen);
	m_eraseButtonRect.draw(Palette::Red);
	size_t selPointCount = 0, selGroupCount = 0;
	for (const auto& s : m_selectedIDs) { if (s.type == SelectType::Point) ++selPointCount; else if (s.type == SelectType::Group) ++selGroupCount; }
	if (selPointCount + selGroupCount >= 2) { m_groupingButtonRect.draw(Palette::Yellow); }
	else { m_groupingButtonRect.draw(Palette::Lightgrey); }
	m_homeButtonRect.draw(Palette::Lightgray);
}
