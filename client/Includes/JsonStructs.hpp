#pragma once


#include <nlohmann/json.hpp>


namespace ns
{
	struct color
	{
		unsigned char r;
		unsigned char g;
		unsigned char b;
		unsigned char alpha;
	};

	void to_json(nlohmann::json& j, const color& rgb)
	{ 
		j = nlohmann::json{{"red", rgb.r}, {"green", rgb.g}, {"blue", rgb.b}, {"alpha", rgb.alpha}};
	}

	void from_json(const nlohmann::json& j, color& rgb)
	{
		j.at("red").get_to(rgb.r);
		j.at("green").get_to(rgb.g);
		j.at("blue").get_to(rgb.b);
		j.at("alpha").get_to(rgb.alpha);
	}

	struct vector2
	{
		double x;
		double y;
	};

	void to_json(nlohmann::json& j, const vector2& vec2)
	{
		j = nlohmann::json{{"x", vec2.x}, {"y", vec2.y}};
	}

	void from_json(const nlohmann::json& j, vector2& vec2)
	{
		j.at("x").get_to(vec2.x);
		j.at("y").get_to(vec2.y);
	}

} // namespace ns