#pragma once

# include <Siv3D.hpp>
# include "Stage.hpp"

class StageSelectScene;

class Game {
	Array<std::unique_ptr<Stage>> m_stages;
	Optional<size_t> m_currentStageIndex;
	std::unique_ptr<StageSelectScene> m_stageSelectScene;
public:
	Game();
	~Game();
	void selectStage(size_t index);
	void exitStage();
	void update();
	void draw() const;
};
