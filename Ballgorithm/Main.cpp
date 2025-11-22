# include <Siv3D.hpp>
# include "Game.hpp"

void Main()
{
	Game game;
	FontAsset::Register(U"Regular", FontMethod::MSDF, 30);
	Scene::SetBackground(Palette::Antiquewhite);
	while (System::Update())
	{
		ClearPrint();
		game.update();
		game.draw();
	}
}
