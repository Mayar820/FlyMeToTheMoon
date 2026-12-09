#include "UiStyle.h"
#include <cmath>

namespace FlyMoon
{

namespace UiStyle
{
	sf::ConvexShape MakeRoundedRect(sf::Vector2f Position, sf::Vector2f Size, float Radius, int PointsPerCorner)
	{
		const float PI = 3.14159265f;
		sf::ConvexShape Shape(PointsPerCorner * 4);

		// Corner centers, clockwise from top-left, with the angle each corner arc starts at
		const sf::Vector2f Centers[4] = {
			{ Radius, Radius }, { Size.x - Radius, Radius },
			{ Size.x - Radius, Size.y - Radius }, { Radius, Size.y - Radius } };
		const float StartAngles[4] = { PI, 1.5f * PI, 0.f, 0.5f * PI };

		int Index = 0;
		for (int Corner = 0; Corner < 4; Corner++)
		{
			for (int Step = 0; Step < PointsPerCorner; Step++)
			{
				float Angle = StartAngles[Corner] + (0.5f * PI) * Step / (PointsPerCorner - 1);
				Shape.setPoint(Index++, Centers[Corner] + sf::Vector2f(std::cos(Angle), std::sin(Angle)) * Radius);
			}
		}

		Shape.setPosition(Position);
		return Shape;
	}


	sf::Text MakeCenteredText(const sf::Font& Font, const std::string& String, unsigned Size, sf::Vector2f Center, sf::Color Fill)
	{
		sf::Text Text(Font, String, Size);
		Text.setFillColor(Fill);
		sf::FloatRect Bounds = Text.getLocalBounds();
		Text.setOrigin(Bounds.position + Bounds.size / 2.f);
		Text.setPosition(Center);
		return Text;
	}


	sf::VertexArray MakeVerticalGradient(sf::Vector2f Size, sf::Color Top, sf::Color Bottom)
	{
		sf::VertexArray Quad(sf::PrimitiveType::TriangleStrip, 4);
		Quad[0] = sf::Vertex{ { 0.f, 0.f }, Top };
		Quad[1] = sf::Vertex{ { Size.x, 0.f }, Top };
		Quad[2] = sf::Vertex{ { 0.f, Size.y }, Bottom };
		Quad[3] = sf::Vertex{ { Size.x, Size.y }, Bottom };
		return Quad;
	}
}

}   // namespace FlyMoon
