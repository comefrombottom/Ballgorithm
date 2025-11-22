#pragma once

# include <Siv3D.hpp>
# include "Domain.hpp"
# include "GeometryUtils.hpp"

struct StartBallState { double radius; size_t kind; };
struct Ball { P2Body body; size_t kind; };

class Stage;

class IQuery {
public:
	virtual ~IQuery() = default;
	virtual void startSimulation(Stage& stage) = 0;
	virtual bool checkSimulationResult(const Stage& stage) = 0;
};

class SampleQuery : public IQuery {
	Array<Optional<StartBallState>> m_startBalls;
	Array<Optional<size_t>> m_goalAreaToBeFilled; // ゴールエリアごとに、どの種類のボールを入れるべきか
public:
	SampleQuery(const Array<Optional<StartBallState>>& startBalls, const Array<Optional<size_t>>& goalAreaToBeFilled)
		: m_startBalls(startBalls), m_goalAreaToBeFilled(goalAreaToBeFilled) {}
	void startSimulation(Stage& stage) override;
	bool checkSimulationResult(const Stage& stage) override;
};
