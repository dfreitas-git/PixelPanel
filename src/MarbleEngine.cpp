
#include "MarbleEngine.h"

    void MarbleEngine::reset() {

        marbleCount_ = 0;
        gravityX_ = 0.0f;
        gravityY_ = 0.0f;

        // Clear the board
        for (int y = 0; y < ROWS; y++) {
            for (int x = 0; x < COLUMNS; x++) {
                occupancy_[y][x] = EMPTY_CELL;
            }
        }
    }

    void MarbleEngine::clearObstacles() { 
        for (int y = 0; y < ROWS; y++) {
            for (int x = 0; x < COLUMNS; x++) {
                if(occupancy_[y][x] == OBSTACLE_CELL) {
                    occupancy_[y][x] = EMPTY_CELL;
                }
            }
        }
    }

    void MarbleEngine::clearMarbles() { 
        marbleCount_=0;
        for (int y = 0; y < ROWS; y++) {
            for (int x = 0; x < COLUMNS; x++) {
                if(occupancy_[y][x] != OBSTACLE_CELL) {
                    occupancy_[y][x] = EMPTY_CELL;
                }
            }
        }
    }

    bool MarbleEngine::setObstacle(int x, int y) {

        if (x < 0 || x >= COLUMNS ||
            y < 0 || y >= ROWS)
            return false;
    
        if (occupancy_[y][x] >= 0)
            return false;
    
        occupancy_[y][x] = OBSTACLE_CELL;
        return true;
    }

    bool MarbleEngine::isObstacle(int x, int y) const {

        if (x < 0 || x >= COLUMNS ||
            y < 0 || y >= ROWS)
            return false;
    
        return occupancy_[y][x] == OBSTACLE_CELL;
    }

    bool MarbleEngine::addMarble(float x, float y, MyRGB color) {

        if (marbleCount_ >= MAX_MARBLES)
            return false;
    
        if (x < 0.0f || x > COLUMNS - 1 ||
            y < 0.0f || y > ROWS - 1)
            return false;
    
        int cellX = lroundf(x);
        int cellY = lroundf(y);
    
        if (occupancy_[cellY][cellX] != EMPTY_CELL)
            return false;
    
        Marble& m = marbles_[marbleCount_];
    
        m.x = x;
        m.y = y;
        m.vx = 0.0f;
        m.vy = 0.0f;
        m.color = color;
    
        occupancy_[cellY][cellX] = marbleCount_;
        marbleCount_++;
    
        return true;
    }

    bool MarbleEngine::isCellAvailable(int x, int y, int index) const {
        if (x < 0 || x >= COLUMNS ||
            y < 0 || y >= ROWS)
            return false;
    
        int16_t occupant = occupancy_[y][x];
        return occupant == EMPTY_CELL || occupant == index;
    }

    void MarbleEngine::setGravity(float gx, float gy) {
        gravityX_ = gx;
        gravityY_ = gy;
    }

    void MarbleEngine::setDrag(float drag) {
        drag_ = drag;
    }

    void MarbleEngine::update(float dt) {
        for (int i = 0; i < marbleCount_; i++) {
            updateMarble(i, dt);
        }
    }

    void MarbleEngine::updateMarble(int index, float dt) {

        Marble& m = marbles_[index];
    
        // Apply acceleration
        m.vx += gravityX_ * dt;
        m.vy -= gravityY_ * dt;  // Reversed the direction as it was more intutive on the vertical panel
    
        // Apply drag
        float damping = expf(-drag_ * dt);
        m.vx *= damping;
        m.vy *= damping;
    
        // Stop very slow coasting
        if (gravityX_ == 0.0f && fabsf(m.vx) < MIN_VELOCITY)
            m.vx = 0.0f;
    
        if (gravityY_ == 0.0f && fabsf(m.vy) < MIN_VELOCITY)
            m.vy = 0.0f;
    
        // Limit velocity
        m.vx = constrain(m.vx, -MAX_VELOCITY, MAX_VELOCITY);
        m.vy = constrain(m.vy, -MAX_VELOCITY, MAX_VELOCITY);
    
        int cellX = lroundf(m.x);
        int cellY = lroundf(m.y);
    
        // -------------------------------------------------
        // Attempt X movement
        // -------------------------------------------------
    
        float nextX = m.x + m.vx * dt;
        int nextCellX = lroundf(nextX);
    
        if (nextX >= 0.0f && nextX <= COLUMNS - 1 &&
            isCellAvailable(nextCellX, cellY, index)) {
    
            if (nextCellX != cellX) {
                occupancy_[cellY][cellX] = EMPTY_CELL;
                occupancy_[cellY][nextCellX] = index;
                cellX = nextCellX;
            }
    
            m.x = nextX;
    
        } else {

            // Only deflect when colliding with a stationary obstacle
            if (isObstacle(nextCellX, cellY)) {
        
                bool obstacleBelow =
                    isObstacle(nextCellX, cellY - 1);
        
                bool obstacleAbove =
                    isObstacle(nextCellX, cellY + 1);
        
                // Obstacle extends upward; deflect downward
                if (obstacleAbove && !obstacleBelow &&
                    isCellAvailable(cellX, cellY - 1, index) &&
                    isCellAvailable(nextCellX, cellY - 1, index)) {
        
                    m.vy -= fabsf(m.vx) * DEFLECTION_FACTOR;
                }
        
                // Obstacle extends downward; deflect upward
                else if (obstacleBelow && !obstacleAbove &&
                         isCellAvailable(cellX, cellY + 1, index) &&
                         isCellAvailable(nextCellX, cellY + 1, index)) {
        
                    m.vy += fabsf(m.vx) * DEFLECTION_FACTOR;
                }
            }

            m.vx *= COLLISION_RETENTION;
        }
    
        // -------------------------------------------------
        // Attempt Y movement
        // -------------------------------------------------
    
        m.vy = constrain(m.vy, -MAX_VELOCITY, MAX_VELOCITY);
        float nextY = m.y + m.vy * dt;
        int nextCellY = lroundf(nextY);
    
        if (nextY >= 0.0f && nextY <= ROWS - 1 &&
            isCellAvailable(cellX, nextCellY, index)) {
    
            if (nextCellY != cellY) {
                occupancy_[cellY][cellX] = EMPTY_CELL;
                occupancy_[nextCellY][cellX] = index;
            }
    
            m.y = nextY;
    
        } else {
            // look and see if we are at a diagonal edge, if so nudge it orthogonally
            // Only deflect when colliding with a stationary obstacle
            if (isObstacle(cellX, nextCellY)) {
        
                bool obstacleLeft = isObstacle(cellX - 1, nextCellY);
                bool obstacleRight = isObstacle(cellX + 1, nextCellY);
        
                // Obstacle extends to the right; deflect left
                if (obstacleRight && !obstacleLeft &&
                    isCellAvailable(cellX - 1, cellY, index) &&
                    isCellAvailable(cellX - 1, nextCellY, index)) {
        
                    m.vx -= fabsf(m.vy) * DEFLECTION_FACTOR;
                }
        
                // Obstacle extends to the left; deflect right
                else if (obstacleLeft && !obstacleRight &&
                         isCellAvailable(cellX + 1, cellY, index) &&
                         isCellAvailable(cellX + 1, nextCellY, index)) {
        
                    m.vx += fabsf(m.vy) * DEFLECTION_FACTOR;
                }
            }
        
            m.vy *= COLLISION_RETENTION;
        }
    }


    int MarbleEngine::getMarbleCount() const {
        return marbleCount_;
    }

    const MarbleEngine::Marble& MarbleEngine::getMarble(int index) const {
        return marbles_[index];
    }
