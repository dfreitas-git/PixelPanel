
#include "MarbleMazeScene.h"
#include "mazes.h"

void MarbleMazeScene::begin() {
    startNewGame();
    uint32_t now = millis();
    lastRenderMs_ = now;
    lastPhysicsMs_ = now;
    marbleEngine_.reset();
    marbleEngine_.setDrag(1.0);
    initializeBoard();
    initializeMarble();
}

void MarbleMazeScene::startNewGame() {
    const uint32_t now = millis();
    roundStartMs_ = now;
    lastPhysicsMs_ = now;
    lastRenderMs_ = now;
    roundTimeMs_ = 0;

    enter(State::Playing);
}

void MarbleMazeScene::enter(State state) {
    state_ = state;
}


void MarbleMazeScene::onSingleClick() {
    marbleEngine_.clearObstacles();
    marbleEngine_.clearMarbles();
    
    if (state_ == State::Playing) {
        currentLevel_ = (currentLevel_ + 1) % Mazes::NUM_LEVELS;
    }

    loadMaze(Mazes::levels[currentLevel_]);
    initializeMarble();
    startNewGame();
}


//########################################################################
//  Read the maze from the ascii map with the following characters used to 
//  mark the cells:
//    #	Wall
//    .	Open space
//    S	Starting location
//    H	Drop-hole
//    F	Finish cell
//########################################################################
void MarbleMazeScene::loadMaze( const char (*maze)[COLUMNS + 1]) {

    marbleEngine_.clearMarbles();
    marbleEngine_.clearObstacles();
    clearBoardCells();

    for (int row = 0; row < ROWS; row++) {

        // Convert text rows to bottom-left origin
        int y = ROWS - 1 - row;

        for (int x = 0; x < COLUMNS; x++) {

            switch (maze[row][x]) {

                case '#':
                    marbleEngine_.setObstacle(x, y);
                    break;

                case 'S':
                    marbleStartX_ = x;
                    marbleStartY_ = y;
                    break;

                case 'H':
                    setCell(x, y, CellType::DropHole);
                    break;

                case 'F':
                    setCell(x, y, CellType::Finish);
                    break;
            }
        }
    }
}

void MarbleMazeScene::clearBoardCells() {
    for (int y=0; y< ROWS; y++) {
        for (int x=0; x< COLUMNS; x++) {
            setCell(x,y,CellType::Normal);
        }
    }
}
void MarbleMazeScene::setCell(int x, int y, CellType type) {
    boardCells_[y][x] = type;
}

MarbleMazeScene::CellType MarbleMazeScene::getCell(int x, int y) const {
    return boardCells_[y][x];
}

void MarbleMazeScene::processPose(const WandPacket& packet) {

    // So we don't apply board angle around neutral wand position
    float fbAngle = applyDeadband(packet.pitch);
    float lrAngle = applyDeadband(packet.roll);

    float gx = GRAVITY * sinf(lrAngle);
    float gy = GRAVITY * sinf(fbAngle);

    marbleEngine_.setGravity(gx, gy);
}

void MarbleMazeScene::initializeMarble() {

    marbleEngine_.addMarble(marbleStartX_, marbleStartY_, marbleColor_);

}

float MarbleMazeScene::applyDeadband(float angle) const {

    angle = constrain(angle, -MAX_TILT, MAX_TILT);
    float magnitude = fabsf(angle);

    if (magnitude <= TILT_DEADBAND)
        return 0.0f;

    magnitude = (magnitude - TILT_DEADBAND) *
                MAX_TILT / (MAX_TILT - TILT_DEADBAND);

    return copysignf(magnitude, angle);
}

void MarbleMazeScene::initializeBoard() {
    currentLevel_ = 0;
    loadMaze(Mazes::levels[currentLevel_]);
}

void MarbleMazeScene::renderBoard(PixelFramebuffer& fb) { 
    for (int y=0; y< ROWS; y++) {
        for (int x=0; x< COLUMNS; x++) {
            if(marbleEngine_.isObstacle(x,y)) {
                graphics_.writePixel( fb.data(), x, y, c_.darkblue);
            }
            if(getCell(x,y) == CellType::DropHole) {
                graphics_.writePixel( fb.data(), x, y, c_.red);
            }
            if(getCell(x,y) == CellType::Finish) {
                graphics_.writePixel( fb.data(), x, y, c_.green);
            }
        }
    }
}

void MarbleMazeScene::renderMarble(PixelFramebuffer& fb) { 

    for (int i = 0; i < marbleEngine_.getMarbleCount(); i++) {
        const auto& marble = marbleEngine_.getMarble(i);
        graphics_.writePixel( fb.data(), lroundf(marble.x), lroundf(marble.y), marble.color);
    }
}

void MarbleMazeScene::checkMarbleLocation() {

    if (marbleEngine_.getMarbleCount() == 0)
        return;

    const auto& marble = marbleEngine_.getMarble(0);

    int x = lroundf(marble.x);
    int y = lroundf(marble.y);

    switch (boardCells_[y][x]) {

        case CellType::DropHole:
            marbleEngine_.clearMarbles();
            state_ = State::GameOver;
            break;

        case CellType::Finish:
            roundTimeMs_ = millis() - roundStartMs_;
            if(bestTimeMs_[currentLevel_] == 0 || roundTimeMs_ < bestTimeMs_[currentLevel_]) {
                bestTimeMs_[currentLevel_] = roundTimeMs_;
            }
            state_ = State::Result;
            break;

        case CellType::Normal:
            break;
    }
}

void MarbleMazeScene::drawCentered(PixelFramebuffer& fb, const char* text, int y, MyRGB color) {
    // Existing font occupies 6 columns per character.
    int len = 0;
    while (text[len] != '\0') ++len;
    graphics_.drawString(fb.data(), text, (PANEL_WIDTH - 6 * len) / 2, y, color, {0, 0, 0});
}

void MarbleMazeScene::renderScore(PixelFramebuffer& fb) {

    char str[8];
    drawCentered(fb, "TIME",22, c_.blue);
    snprintf(str, sizeof(str), "Y:%d", roundTimeMs_/1000);
    drawCentered(fb, str, 12, c_.green);
    snprintf(str, sizeof(str), "B:%d", bestTimeMs_[currentLevel_]/1000);
    drawCentered(fb, str, 2, c_.yellow);
}

void MarbleMazeScene::renderGameOver(PixelFramebuffer& fb) {

    drawCentered(fb, "FELL",22, c_.darkred);
    drawCentered(fb, "INTO", 13, c_.darkred);
    drawCentered(fb, "HOLE!", 4, c_.darkred);
}

void MarbleMazeScene::render(PixelFramebuffer& fb) {

    const uint32_t now = millis();

    if(state_ == State::Playing) {
        // Additional protection on millis underflow.  Never allow an animation to lock
        // out the processor having to catch up on an arbitrarily large backlog.
        constexpr int MAX_CATCHUP_STEPS = 5;
        int steps = 0;

        while (state_ == State::Playing && now - lastPhysicsMs_ >= PHYSICS_PERIOD_MS && steps < MAX_CATCHUP_STEPS) {
            lastPhysicsMs_ += PHYSICS_PERIOD_MS;
            marbleEngine_.update(PHYSICS_PERIOD_MS / 1000.0f);
            checkMarbleLocation();
        }
        if (now - lastPhysicsMs_ >= PHYSICS_PERIOD_MS) {
            lastPhysicsMs_ = now;
        }
    }
    if (now - lastRenderMs_ < RENDER_PERIOD_MS)
        return;

    lastRenderMs_ = now;

    fb.clear();

    switch (state_) {
        case State::Playing : 
            renderMarble(fb);
            renderBoard(fb);
            break;

        case State::Result :
            renderScore(fb);
            break;

        case State::GameOver:
            renderGameOver(fb);
            break;
    }
}


