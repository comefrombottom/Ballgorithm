# include "StageSelectScene.hpp"
# include "Game.hpp"

void StageSelectScene::update(Game& game)
{
	if (KeyDown.down()) { m_selectedStage = (m_selectedStage + 1) % m_stageNames.size(); }
	if (KeyUp.down()) { m_selectedStage = (m_selectedStage + m_stageNames.size() - 1) % m_stageNames.size(); }
	if (KeyEnter.down()) { game.selectStage(m_selectedStage); }
}

void StageSelectScene::draw() const
{
	FontAsset(U"Regular")(U"Select Stage").draw(50, 50, Palette::Black);
	for (size_t i = 0; i < m_stageNames.size(); ++i) {
		ColorF color = (i == m_selectedStage) ? Palette::Orange : Palette::Black;
		FontAsset(U"Regular")(m_stageNames[i]).draw(100, 150 + i * 50, color);
	}
}
