# include "Query.hpp"
# include "Stage.hpp"

void SampleQuery::startSimulation(Stage& stage)
{
	for (size_t i = 0; i < Min(m_startBalls.size(), stage.m_startCircles.size()); ++i) {
		const auto& state = m_startBalls[i];
		if (not state) continue;
		const auto& pos = stage.m_startCircles[i].circle.center;
		auto circleBody = createCircle(stage.m_world, P2Dynamic, Circle{ pos,state->radius });
		stage.m_startBallsInWorld.push_back(Ball{ circleBody, state->kind });
	}
}

bool SampleQuery::checkSimulationResult(const Stage& stage)
{
	Array<Array<size_t>> reachedGoalAreas(stage.m_goalAreas.size());
	for (auto [i, r] : Indexed(stage.m_goalAreas)) {
		for (const auto& c : stage.m_startBallsInWorld) {
			if (r.rect.contains(c.body.getPos())) {
				reachedGoalAreas[i].push_back(c.kind);
			}
		}
	}
	if (reachedGoalAreas.size() == m_goalAreaToBeFilled.size()) {
		bool allOk = true;
		for (size_t i = 0; i < m_goalAreaToBeFilled.size(); ++i) {
			const auto& requiredKinds = m_goalAreaToBeFilled[i];
			const auto& reachedKinds = reachedGoalAreas[i];
			if (requiredKinds) {
				if (reachedKinds.size() == 1 and requiredKinds.value() == reachedKinds[0]) {
					// OK
				}
				else { allOk = false; break; }
			}
			else {
				if (reachedKinds.size() == 0) {
					// OK
				}
				else { allOk = false; break; }
			}
		}
		return allOk;
	}
	return false;
}
