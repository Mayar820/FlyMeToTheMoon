#include "UiStyle.h"
#include <algorithm>
#include <cmath>

ConvexShape MakeRoundedRect(Vector2f position, Vector2f size, float radius, int pointsPerCorner)
{
	const float PI = 3.14159265f;
	ConvexShape shape(pointsPerCorner * 4);

	// Corner centers clockwise from top-left, and the angle where each corner's arc starts
	Vector2f centers[4] = { { radius, radius }, { size.x - radius, radius }, { size.x - radius, size.y - radius }, { radius, size.y - radius } };
	float startAngles[4] = { PI, 1.5f * PI, 0, 0.5f * PI };

	int index = 0;
	for (int corner = 0; corner < 4; corner++)
	{
		for (int step = 0; step < pointsPerCorner; step++)
		{
			float angle = startAngles[corner] + (0.5f * PI) * step / (pointsPerCorner - 1);
			shape.setPoint(index, centers[corner] + Vector2f(cos(angle), sin(angle)) * radius);
			index++;
		}
	}

	shape.setPosition(position);
	return shape;
}

Text MakeCenteredText(const Font& font, const string& str, unsigned size, Vector2f center, Color color)
{
	Text text(font, str, size);
	text.setFillColor(color);
	FloatRect bounds = text.getLocalBounds();
	text.setOrigin(bounds.position + bounds.size / 2.f);
	text.setPosition(center);
	return text;
}

void SetLetterSpacingCentered(Text& text, float spacing)
{
	text.setLetterSpacing(spacing);
	FloatRect bounds = text.getLocalBounds();   // measured again, now with the wider spacing
	text.setOrigin(bounds.position + bounds.size / 2.f);
}

VertexArray MakeVerticalGradient(Vector2f size, Color top, Color bottom)
{
	VertexArray quad(PrimitiveType::TriangleStrip, 4);
	quad[0] = Vertex{ { 0, 0 }, top };
	quad[1] = Vertex{ { size.x, 0 }, top };
	quad[2] = Vertex{ { 0, size.y }, bottom };
	quad[3] = Vertex{ { size.x, size.y }, bottom };
	return quad;
}

Color Faded(Color color, float alpha01)
{
	color.a = (uint8_t)(color.a * clamp(alpha01, 0.f, 1.f));
	return color;
}

float EaseOutCubic(float t)
{
	t = clamp(t, 0.f, 1.f);
	return 1 - pow(1 - t, 3.f);
}
