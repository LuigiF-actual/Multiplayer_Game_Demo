#pragma once

#ifdef _WIN32
#define NOGDI
#define NOUSER
#endif

#include "raylib.h"

class Player
{
  public:
    Player(int t_PlayerId) 
        : 
        m_PlayerId(t_PlayerId) 
    {}

    void Update()
    {
        MovePlr();
        Draw();
    }

    void Draw()
    {
        DrawRectangleRec(m_Body, m_Color);
    }

    Vector2 PlayerPos() const
    {
        return {m_Body.x, m_Body.y};
    }

    void MoveToTarget()
    {
		Vector2 newPos = Vector2MoveTowards({m_Body.x, m_Body.y}, m_Target, m_Speed*2.0f * GetFrameTime());

        m_Body.x = newPos.x;
		m_Body.y = newPos.y;
    }

    void SetTarget(Vector2 t_Target)
    {
		m_Target = t_Target;
    }

    void setPlayerPos(Vector2 newPos)
    {
        m_Body.x = newPos.x;
        m_Body.y = newPos.y;
    }

    void setPlayerColor(Color t_Color)
    {
		m_Color = t_Color;
    }

    int m_PlayerId{};

  private:
    void MovePlr()
    {
        float deltaT = GetFrameTime();

        if (IsKeyDown(KEY_W))
        {
			m_Body.y -= m_Speed * deltaT;
        }
        if (IsKeyDown(KEY_S))
        {
			m_Body.y += m_Speed * deltaT;
        }
        if (IsKeyDown(KEY_A))
        {
			m_Body.x -= m_Speed * deltaT;
        }
        if (IsKeyDown(KEY_D))
        {
			m_Body.x += m_Speed * deltaT;
        }
    }

  private:
	Vector2 m_Target{100.0f,100.0f};
    float m_Speed{550.0f};
    Color m_Color{RED};
    Rectangle m_Body{100, 100, 250, 250};
};