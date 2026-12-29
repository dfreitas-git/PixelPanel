
/*
    MarbleMazeScene implements a maze board that the user will guide a marble around
    by tilting the board using pose controls (roll/pitch).  Watch out for the open holes (in red).
    If the marble drops in, game over!  This game makes use of the MarbleEngine we developed
    for the PixelMarblesScene.

    Single click while in a maze scene will rotate you to a new maze.
    Single click while in the results or gameOver screen will restart the current maze over.

    See mazes.h for software architecture diagram
*/

#pragma once
#include <Arduino.h>
#include "Scene.h"
#include "graphicsPrimitives.h"
#include "MarbleEngine.h"
#include "mazes.h"


class MarbleMazeScene : public Scene {
public:
    explicit MarbleMazeScene(GraphicsPrimitives& graphics) : graphics_(graphics) {}
    const char* name() const override { return "MAZE"; }
    void begin() override;
    void onSingleClick() override;
    void processPose(const WandPacket& packet) override;
    void render(PixelFramebuffer& framebuffer) override;
    int preferredDiffuserPosition() const override { return 0; }

private:
    palette c_;
    GraphicsPrimitives& graphics_;
    MarbleEngine marbleEngine_;

    enum class State { Playing, GameOver, Result };
    enum class CellType : uint8_t {
        Normal,
        DropHole,
        Finish
    };

    CellType boardCells_[ROWS][COLUMNS] = {};

    State state_ = State::Playing;

    // Desired number of marbles for this scene.
    // Must not exceed MarbleEngine MAX_MARBLES storage capacity.
    static constexpr int NUM_MARBLES = 1;
    static_assert(NUM_MARBLES <= MarbleEngine::getMaxMarbles(),
              "Scene marble count exceeds engine capacity");

    MyRGB marbleColor_ = {c_.yellow};
    int marbleStartX_ = 0;
    int marbleStartY_ = 0;
    static constexpr float MAX_TILT = PI / 6.0f;
    static constexpr float TILT_DEADBAND = 3.0f * PI / 180.0f;
    float applyDeadband(float angle) const;
    static constexpr float GRAVITY = 40.0f;
    uint16_t const RENDER_PERIOD_MS = 20;
    static constexpr uint32_t PHYSICS_PERIOD_MS = 10;
    static_assert( MarbleEngine::getMaxVelocity() * (PHYSICS_PERIOD_MS / 1000.0f) <= 1.0f,
               "Max marble displacement exceeds one pixel per physics cycle");
    uint32_t lastPhysicsMs_ = 0;
    uint32_t roundStartMs_ = 0;
    uint32_t bestTimeMs_[Mazes::NUM_LEVELS] = {};
    int roundTimeMs_ = 0; 
    uint32_t lastRenderMs_ = 0;
    int currentLevel_ = 0;
    void startNewGame();
    void enter(State state);
    void initializeBoard();
    void clearBoardCells();
    void setCell(int x, int y, CellType type);
    CellType getCell(int x, int y) const;
    void initializeMarble();
    void checkMarbleLocation();
    void renderBoard(PixelFramebuffer& framebuffer);
    void renderMarble(PixelFramebuffer& framebuffer);
    void renderScore(PixelFramebuffer& fb);
    void renderGameOver(PixelFramebuffer& fb);
    void loadMaze( const char (*maze)[COLUMNS + 1]);
    void drawCentered(PixelFramebuffer& fb, const char* text, int y, MyRGB color);

};
