
#include "MarshmallowRoastScene.h"
#include "Globals.h"


void MarshmallowRoastScene::begin() {
    startNewGame();

    uint32_t now = millis();
    lastRenderMs_ = now;
    lastPhysicsMs_ = now;
    lastFireMs_ = now;
    bestTimeMs_ = 0;

    updateStick();
    updateFire();
}

void MarshmallowRoastScene::onSingleClick() { 
    if(state_ == State::Result ) {
        startNewGame(); 
    }
}

void MarshmallowRoastScene::processPose(const WandPacket& packet) {

    // Pitch controls the height of the marshmallow over the fire 
    const float pitch = constrain(packet.pitch, -PI / 6, PI / 6);
    stick_.angle = PI + pitch ;  
}

void MarshmallowRoastScene::enter(State state) {
    state_ = state;
    stateStartMs_ = millis();
}

void MarshmallowRoastScene::startNewGame() {
    roundStartMs = millis();
    lastParticleMs_ = 0;
    lastParticleInitMs_ = 0;
    ignitionTime_ = 0.0f;
    marshmallowFalling_ = false;
    marshmallowBurned_ = false;
    sparksInited_=false;
    mm_.doneness = 0.0f;
    mm_.temperature = AMBIENT_TEMP;
    mmColor_ = c_.white;
    fireIntensity_ = 1.0f;
    flareActive_ = false;
    nextFlareMs_ = millis() + random(3000, 6000);
    initExtraBrowning();

    // Reset any still active particles
    for (auto& particle : sp_) {
        particle.active = false;
        particle.vy = defaultVy_;
        particle.vx = 0.0;
    }

    enter(State::Roasting);
}


void MarshmallowRoastScene::render(PixelFramebuffer& fb) {

    const uint32_t now = millis();

    if (now - lastRenderMs_ < RENDER_PERIOD_MS)
        return;

    float dt = (now - lastPhysicsMs_) / 1000.0f;
    lastPhysicsMs_ = now;
    lastRenderMs_ = now;

    updateStick();


    if (state_ == State::Roasting) {
        updateFlare(now);
        updateMarshmallow(dt);
         
        if (now - lastParticleMs_ >= PARTICLE_PERIOD_MS) {
            lastParticleMs_=now;
            updateParticle();
        }
    }

    if (state_ == State::Burned) {
        updateBurned(dt);

        if (now - lastParticleMs_ >= PARTICLE_PERIOD_MS) {
            lastParticleMs_=now;
            updateParticle();
        }
    }

    if (now - lastFireMs_ >= FIRE_PERIOD_MS) {
        lastFireMs_ = now;
        updateFire();
    }

    fb.clear();

    switch (state_) {

        case State::Roasting : 
            renderStick(fb);
            renderMarshmallow(fb);
            renderFire(fb);
            renderParticles(fb);
            break;

        case State::Result :
            renderScore(fb);
            break;

        case State::Burned:
            renderStick(fb);
            renderBurned(fb);
            renderFire(fb);
            renderParticles(fb);
            break;
    }
}

void MarshmallowRoastScene::burnMarshmallow() {
    marshmallowBurned_ = true;
    fireIntensity_ = 1.0f;
    enter(State::Burned);
}

void MarshmallowRoastScene::finishRound() {
    roundTimeMs_ = millis() - roundStartMs;
    if(bestTimeMs_ == 0 || roundTimeMs_ < bestTimeMs_) {
        bestTimeMs_ = roundTimeMs_;
    }
    enter(State::Result);
}

void MarshmallowRoastScene::renderScore(PixelFramebuffer& fb) {

    char str[8];
    if(marshmallowBurned_) {
        drawCentered(fb, "BURN!",22, c_.yellow);
        drawCentered(fb, "NO", 13, c_.red);
        drawCentered(fb, "SCORE", 4, c_.red);
    } else {
        drawCentered(fb, "TIME",22, c_.blue);
        snprintf(str, sizeof(str), "Y:%d", roundTimeMs_/1000);
        drawCentered(fb, str, 12, c_.yellow);
        snprintf(str, sizeof(str), "B:%d", bestTimeMs_/1000);
        drawCentered(fb, str, 2, c_.green);
    }
}

int MarshmallowRoastScene::rXoff(int x, int range) {
    int newX = constrain(x + random(-range,range), 0, COLUMNS-1);
    return(newX);
}
int MarshmallowRoastScene:: rYoff(int y, int range) {
    int newY = constrain(y + random(-range,range), 0, ROWS-1);
    return(newY);
}

void MarshmallowRoastScene::updateFire() {
    for(int i=0; i<NUMBER_OF_FLAMES; i++) {
        flame_[i].v1x = rXoff(i*3-1,2);
        flame_[i].v1y = 0;
        flame_[i].v2x = rXoff(i*3+1,2);

        int baseHeight = (i == 3 || i == 5 || i == 6 || i == 7) ? 8 : 5;
        int height = rYoff(baseHeight, 3);
        float flameHeightScale = 1.0f + 0.5f * (fireIntensity_ - 1.0f);
        flame_[i].v2y = constrain( int(height * flameHeightScale), 0, ROWS - 1);

        flame_[i].v3x = rXoff(i*3+3,2);
        flame_[i].v3y = 0;
        flame_[i].color = flameColors_[random(2)];
    }
}

void MarshmallowRoastScene::renderFire(PixelFramebuffer& fb) {
    for(int i=0; i<NUMBER_OF_FLAMES; i++) {
        graphics_.drawTriangle(fb.data(),
        {flame_[i].v1x, flame_[i].v1y},
        {flame_[i].v2x, flame_[i].v2y},
        {flame_[i].v3x, flame_[i].v3y},
        flame_[i].color);

         // make the flames tips bright
        if(flame_[i].v2y >= 6) {
            graphics_.drawLine(fb.data(), flame_[i].v2x, flame_[i].v2y - 1, flame_[i].v2x, flame_[i].v2y, 1, c_.flameblue);
        }
    }
}

void MarshmallowRoastScene::updateMarshmallow(float dt) {

    if(state_ == State::Roasting) {
        mm_.x = stick_.endX;
        mm_.y = stick_.endY;
    }

    /*
    We defined:
    H(d)=1/(1+(d/k)^2)

    where:
    - d is the marshmallow's distance above the fire's coal bed, in pixels.
    - k controls how quickly heat decreases with distance.
    - H(d) is dimensionless, ranging from 0 to 1.

    A simple temperature with respect to time equation is:
    dT/dt = A * H(d)-B(T-T_ambient)

    where:
    - T is marshmallow temperature.
    - A is the heating rate at maximum fire intensity, in degrees per second.
    - B is the cooling coefficient, in inverse seconds.
    - T_ambient is ambient temperature.

     If marshmallow is cooler than ambient, then it heats
    */
    
    float d = max(0.0f, mm_.y - COAL_Y);
    float normalized = d / HEAT_SCALE;
    float heat = (1.0f / (1.0f + normalized * normalized)) * fireIntensity_;
    float heating = HEATING_RATE * heat;
    float cooling = COOLING_RATE * (mm_.temperature - AMBIENT_TEMP);

    mm_.temperature += (heating - cooling) * dt;

    float cookingTemp = max(0.0f, mm_.temperature - COOKING_THRESHOLD);
    mm_.doneness += cookingTemp * COOKING_RATE * dt;

    if(mm_.doneness >= 100) {
        finishRound();
        return;
    }

    if(mm_.temperature > PARTICLE_START_TEMP) {
        initParticle(ParticleType::Smoke);
    }
    if (mm_.temperature > IGNITION_TEMP) {
        ignitionTime_ += dt;
    } else {
        ignitionTime_ = max(0.0f, ignitionTime_ - dt * 2.0f);
    }
    if (ignitionTime_ >= IGNITION_DELAY) {
        burnMarshmallow();
    }
    if(DEBUG_PRINT == 4) {
        Serial.print(F("dt: ")); Serial.print(dt); 
        Serial.print(F("  distance: ")); Serial.print(d); 
        Serial.print(F("  heat: ")); Serial.print(heat); 
        Serial.print(F("  heating: ")); Serial.print(heating); 
        Serial.print(F("  cooling: ")); Serial.print(cooling); 
        Serial.print(F("  mm_.temperature: ")); Serial.print(mm_.temperature); 
        Serial.print(F("  ignitionTime_: ")); Serial.print(ignitionTime_);
        Serial.print(F("  mm_.doneness: ")); Serial.println(mm_.doneness);
    }
}
 
MyRGB MarshmallowRoastScene::lerpColor(const MyRGB& a, const MyRGB& b, float t) {
    t = constrain(t, 0.0f, 1.0f);

    return {
        static_cast<uint8_t>(a.r + (b.r - a.r) * t),
        static_cast<uint8_t>(a.g + (b.g - a.g) * t),
        static_cast<uint8_t>(a.b + (b.b - a.b) * t)
    };
}

MyRGB MarshmallowRoastScene::getDonenessColor(float doneness) {
    MyRGB lerpedColor;

    if (doneness < 50.0f) {
        lerpedColor = lerpColor(c_.white, c_.mmGolden, doneness / 50.0f);
    }
    else if (doneness < 75.0f) {
        lerpedColor = lerpColor(c_.mmGolden, c_.mmToasted, (doneness - 50.0f) / 25.0f);
    }
    else {
        lerpedColor = lerpColor(c_.mmToasted, c_.mmDark, (doneness - 75.0f) / 25.0f);
    }
    return lerpedColor;
}

void MarshmallowRoastScene::initExtraBrowning() {
    for (int i = 0; i < EXTRA_BROWNING_PIXELS; i++) {
        int x, y;
        bool duplicate;

        do {
            // keep the extraBrowning on the interior of the marshmallow
            x = random(1, 5);
            y = random(1, 5);

            duplicate = false;

            for (int j = 0; j < i; j++) {
                if (browningFactor_[j].x == x &&
                    browningFactor_[j].y == y) {
                    duplicate = true;
                    break;
                }
            }
        } while (duplicate);

        browningFactor_[i].x = x;
        browningFactor_[i].y = y;
        browningFactor_[i].bf = random(150, 200) / 100.0f;
    }
}

void MarshmallowRoastScene::fillRectSprite(MyRGB color) {
    for (int y = 0; y < MM_SIZEY; y++) {
        for (int x = 0; x < MM_SIZEX; x++) {
            mmSpritePixels_[y][x] = color;
        }
    }
}

void MarshmallowRoastScene::renderMarshmallow(PixelFramebuffer& fb) {

    float x =  stick_.endX;
    float y =  stick_.endY;
    float angle = stick_.angle;

    mmColor_ = getDonenessColor(mm_.doneness);

    fillRectSprite(mmColor_);

    // Now pixels from the extraBrowning set that get an accelerated doneness
    for(int i=0; i<EXTRA_BROWNING_PIXELS; i++) {
        mmSpritePixels_[browningFactor_[i].y] [browningFactor_[i].x] =
            getDonenessColor(mm_.doneness * browningFactor_[i].bf);
    }

    // need to send in degrees (not radians) as that's what the library expects
    graphics_.drawTexturedRect( fb.data(), x, y, MM_SIZEX, MM_SIZEY, 180.0f - angle * 180.0f / PI, &mmSpritePixels_[0][0]);
}

void MarshmallowRoastScene::updateBurned(float dt) {
    if(!sparksInited_) {
        initParticle(ParticleType::Smoke);
    }

    if (!marshmallowFalling_) {
        mm_.x = stick_.endX;
        mm_.y = stick_.endY;

        if (mm_.y >= DROP_HEIGHT) {
            marshmallowFalling_ = true;
            mm_.vy = 0.0f;
        }
    } else {
        mm_.vy -= DROP_ACCELERATION * dt;
        mm_.y += mm_.vy * dt;
        if(mm_.y <= COAL_Y)
            mm_.y = 0.0;
    }
    if (marshmallowFalling_ && mm_.y <= COAL_Y) {

        // init a bunch of smoke colored like sparks to float up
        if(!sparksInited_) {
            sparkStartMs_ = millis();
            sparksInited_ = true;
        }
        // Init sparks only for a short period so it looks like a short flare up of sparks
        if(millis() - sparkStartMs_ < SPARK_PERIOD) {
            initParticle(ParticleType::Spark);
        }
        if(millis() - sparkStartMs_ > SPARKS_DONE) {
            enter(State::Result);
        }
    }
}

void MarshmallowRoastScene::renderBurned(PixelFramebuffer& fb) {

    // if the marshmallow burns, it falls away from the stick, 
    // use marshmallow coords else follow the stick
    float x,y;

    if (marshmallowFalling_) {
        x = mm_.x;
        y = mm_.y;
    } else {
        x = stick_.endX;
        y = stick_.endY;
    }
    float angle = stick_.angle;

    // Draw the burnt outline of the marshmallow
    graphics_.drawRect(fb.data(),x-mm_.width/2, y-mm_.width/2, x+mm_.width/2, y+mm_.width/2, 180.0f - angle * 180.0f / PI ,c_.mmCharred);

    // Overlap a flame pattern
        graphics_.drawTriangle(fb.data(),{int(x-mm_.width/2+random(0,2)), int(y)},{int(x-2), int(y+random(0,4))},{int(x-1+random(-1,1)), int(y)},flameColors_[random(0,2)]);
        graphics_.drawTriangle(fb.data(),{int(x+1+random(0,2)), int(y)},{int(x+2), int(y+random(0,4))},{int(x+mm_.width/2+random(-1,1)), int(y)},flameColors_[random(0,2)]);
        graphics_.drawTriangle(fb.data(),{int(x-2), int(y-mm_.height/2)},{int(x-2-random(0,2)),int( y-1+random(0,4))},{int(x-1), int(y-mm_.height/2)},flameColors_[random(0,2)]);
        graphics_.drawTriangle(fb.data(),{int(x-1), int(y-mm_.height/2)},{int(x-random(0,2)),int( y-1+random(0,4))},{int(x+1), int(y-mm_.height/2)},flameColors_[random(0,2)]);
        graphics_.drawTriangle(fb.data(),{int(x+1), int(y-mm_.height/2)},{int(x+2-random(0,2)),int( y-1+random(0,4))},{int(x+2), int(y-mm_.height/2)},flameColors_[random(0,2)]);
}

void MarshmallowRoastScene::updateStick() {
    stick_.endX = stick_.originX + stick_.length * cosf(stick_.angle);
    stick_.endY = stick_.originY - stick_.length * sinf(stick_.angle);
}

void MarshmallowRoastScene::initParticle(ParticleType type) {

    uint32_t spawnTime;

    if (type == ParticleType::Spark) {
        // These are impact sparks not dependent on marshmallow temperature
        spawnTime = PARTICLE_PERIOD_MS;
    } else {
        // Stagger particles to create a cloud effect. More when the marahmallow temperature rises
        float particleMultiplier = map(mm_.temperature, PARTICLE_START_TEMP, IGNITION_TEMP,36,6) / 6.0;
        spawnTime = constrain(PARTICLE_PERIOD_MS * particleMultiplier, PARTICLE_PERIOD_MS, PARTICLE_PERIOD_MS * 6);
    }

    if(millis() - lastParticleInitMs_ > spawnTime) {
        lastParticleInitMs_ = millis();

        // See if we have any available particles to use
        // Only spawn the first available one
        for (int i = 0; i < NUM_PARTICLES; i++) {
            if(!sp_[i].active) {
                sp_[i].active = true;
                int halfWidth = mm_.width/2;
                sp_[i].x = mm_.x + random(-(halfWidth-1),halfWidth+1);
                sp_[i].y = mm_.y + mm_.height/2;
                sp_[i].decay = defaultDecay_ + random(-2, 3);
                sp_[i].lastUpdateMs = lastParticleInitMs_;
                sp_[i].born = lastParticleInitMs_;
                int ageMultiplier = map(mm_.temperature, PARTICLE_START_TEMP, IGNITION_TEMP,1,4);
                sp_[i].maxAge = defaultMaxAge_ * ageMultiplier;

                if(type == ParticleType::Smoke) {
                    sp_[i].color = c_.darkgray;
                    sp_[i].vx = 0.0f;
                    sp_[i].vy = defaultVy_;
                }

                if(type == ParticleType::Spark) {
                    sp_[i].vy = 40.0f;
                    sp_[i].vx = random(-15,16);
                    sp_[i].maxAge = 500;
                    sp_[i].color = flameColors_[random(0,2)];
                }
                break;
            }
        }
    }
}

void MarshmallowRoastScene::updateParticle() {
    for (int i = 0; i < NUM_PARTICLES; i++) {
        if(sp_[i].active) {
            uint32_t now = millis();
            float dt_s = static_cast <float>(now - sp_[i].lastUpdateMs)/1000.0;  //dt in sec
            sp_[i].lastUpdateMs = now;
            sp_[i].x +=  sp_[i].vx * dt_s;
            sp_[i].y +=  sp_[i].vy * dt_s;
            uint8_t r = sp_[i].color.r;
            uint8_t g = sp_[i].color.g;
            uint8_t b = sp_[i].color.b;
            sp_[i].color.r = (r > sp_[i].decay) ? (r - sp_[i].decay) : 0;
            sp_[i].color.g = (g > sp_[i].decay) ? (g - sp_[i].decay) : 0;
            sp_[i].color.b = (b > sp_[i].decay) ? (b - sp_[i].decay) : 0;
            if(now - sp_[i].born > sp_[i].maxAge) {
                sp_[i].active = false;
            }
        }
    }
}

void MarshmallowRoastScene::renderParticles(PixelFramebuffer& fb) {
    for (int i = 0; i < NUM_PARTICLES; i++) {
        if(sp_[i].active) {
            int length = 2;
            if(sp_[i].y <= ROWS - length) {
                graphics_.drawLine(fb.data(), sp_[i].x, sp_[i].y,sp_[i].x, sp_[i].y+length-1, 1, sp_[i].color);
            }
        }
    }
}

void MarshmallowRoastScene::renderStick(PixelFramebuffer& fb) {
    graphics_.drawLine(fb.data(),lroundf(stick_.originX),lroundf(stick_.originY),lroundf(stick_.endX),lroundf(stick_.endY),1,stickColor_);  
}

void MarshmallowRoastScene::drawCentered(PixelFramebuffer& fb, const char* text, int y, MyRGB color) {
    // Existing font occupies 6 columns per character.
    int len = 0;
    while (text[len] != '\0') ++len;
    graphics_.drawString(fb.data(), text, (PANEL_WIDTH - 6 * len) / 2, y, color, {0, 0, 0});
}

void MarshmallowRoastScene::updateFlare(uint32_t now) {
    constexpr uint32_t RISE_MS = 200;
    constexpr uint32_t HOLD_MS = 600;
    constexpr uint32_t FALL_MS = 1000;

    if (!flareActive_) {
        fireIntensity_ = 1.0f;

        if (now >= nextFlareMs_) {
            flareActive_ = true;
            flareStartMs_ = now;
        }
        return;
    }

    uint32_t elapsed = now - flareStartMs_;

    if (elapsed < RISE_MS) {
        float t = float(elapsed) / RISE_MS;
        fireIntensity_ = 1.0f + (FLARE_PEAK_INTENSITY - 1.0f) * t;
    }
    else if (elapsed < RISE_MS + HOLD_MS) {
        fireIntensity_ = FLARE_PEAK_INTENSITY;
    }
    else if (elapsed < RISE_MS + HOLD_MS + FALL_MS) {
        float t = float(elapsed - RISE_MS - HOLD_MS) / FALL_MS;
        fireIntensity_ = FLARE_PEAK_INTENSITY - (FLARE_PEAK_INTENSITY - 1.0f) * t;
    }
    else {
        fireIntensity_ = 1.0f;
        flareActive_ = false;
        nextFlareMs_ = now + random(FLARE_MIN_INTERVAL_MS, FLARE_MAX_INTERVAL_MS);
    }
}