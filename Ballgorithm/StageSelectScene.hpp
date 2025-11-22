#pragma once

# include <Siv3D.hpp>

class Game;

class StageSelectScene {
	size_t m_selectedStage = 0;
	Array<String> m_stageNames = { U"Stage 1", U"Stage 2", U"Stage 3" };
public:
	void update(Game& game);
	void draw() const;
};
