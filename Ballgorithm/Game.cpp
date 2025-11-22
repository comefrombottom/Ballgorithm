# include "Game.hpp"
# include "StageSelectScene.hpp"

Game::Game()
{
	m_stages.push_back(std::make_unique<Stage>());
	m_stageSelectScene = std::make_unique<StageSelectScene>();
}

Game::~Game() = default;

void Game::selectStage(size_t index)
{
	if (index < m_stages.size()) {
		m_currentStageIndex = index;
	}
}

void Game::exitStage()
{
	m_currentStageIndex.reset();
}

void Game::update()
{
	if (m_currentStageIndex) {
		m_stages[*m_currentStageIndex]->update(*this);
	}
	else {
		m_stageSelectScene->update(*this);
	}
}

void Game::draw() const
{
	if (m_currentStageIndex) {
		m_stages[*m_currentStageIndex]->draw();
	}
	else {
		m_stageSelectScene->draw();
	}
}
