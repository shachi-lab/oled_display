/**
 * The MIT License (MIT)
 *
 * Copyright (c) 2018 by ThingPulse, Daniel Eichhorn
 * Copyright (c) 2018 by Fabrice Weinberg
 * Copyright (c) 2019 by Helmut Tschemernjak - www.radioshuttle.de
 * Copyright (c) 2026 by Shachi-lab
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * ThingPulse invests considerable time and money to develop these open source libraries.
 * Please support us by buying our products (and not the clones) from
 * https://thingpulse.com
 *
 * Modifications for ESP-IDF by Shachi-lab - https://shachi-lab.com
 * - Ported from Arduino framework
 * - Refactored for ESP-IDF component structure
 */

#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "OLEDDisplayUi_def.h"

OLEDDisplayUi_t oledUi;

static uint8_t OLEDDisplayUi_getNextFrameNumber(void);
static void    OLEDDisplayUi_drawIndicator(void);
static void    OLEDDisplayUi_drawFrame(void);
static void    OLEDDisplayUi_drawOverlays(void);
static void    OLEDDisplayUi_tick(void);
static void    OLEDDisplayUi_resetState(void);

inline void yield(void) {
  //Yeld to other tasks
  taskYIELD();
}
inline void delay(uint32_t ms) {
    vTaskDelay(pdMS_TO_TICKS(ms));
}

inline uint32_t OLEDDisplayUi_get_millisec() {
  int64_t ms = esp_timer_get_time() / 1000;
  return (uint32_t)ms;
}

void LoadingDrawDefault(LoadingStage_t* stage, uint8_t progress) {
      OLEDDisplay_setTextAlignment(TEXT_ALIGN_CENTER);
      OLEDDisplay_setFont(ArialMT_Plain_10);
      OLEDDisplay_drawString(64, 18, stage->process);
      OLEDDisplay_drawProgressBar(4, 32, 120, 8, progress);
};


//OLEDDisplayUi_OLEDDisplayUi(OLEDDisplay *display) {
//}

void OLEDDisplayUi_init(OLEDDisplay_t *display) {

  oledUi.display = display;
  oledUi.updateInterval = 33;
  oledUi.indicatorPosition = BOTTOM;
  oledUi.indicatorDirection = LEFT_RIGHT;
  oledUi.activeSymbol = ANIMATION_activeSymbol;
  oledUi.inactiveSymbol = ANIMATION_inactiveSymbol;
  oledUi.frameAnimationDirection   = SLIDE_RIGHT;
  oledUi.lastTransitionDirection = 1;
  oledUi.frameCount = 0;
  oledUi.nextFrameNumber = -1;
  oledUi.overlayCount = 0;
  oledUi.indicatorDrawState = 1;
  oledUi.loadingDrawFunction = LoadingDrawDefault;
  oledUi.updateInterval = 33;
  oledUi.state.lastUpdate = 0;
  oledUi.state.ticksSinceLastStateSwitch = 0;
  oledUi.state.frameState = FIXED;
  oledUi.state.currentFrame = 0;
  oledUi.state.frameTransitionDirection = 1;
  oledUi.state.isIndicatorDrawn = true;
  oledUi.state.manualControl = false;
  oledUi.state.userData = NULL;
  oledUi.shouldDrawIndicators = true;
  oledUi.autoTransition = true;
  OLEDDisplayUi_setTimePerFrame(5000);
  OLEDDisplayUi_setTimePerTransition(500);
}

void OLEDDisplayUi_setTargetFPS(uint8_t fps){
  oledUi.updateInterval = ((float) 1.0 / (float) fps) * 1000;

  oledUi.ticksPerFrame = oledUi.timePerFrame / oledUi.updateInterval;
  oledUi.ticksPerTransition = oledUi.timePerTransition / oledUi.updateInterval;
}

// -/------ Automatic controll ------\-

void OLEDDisplayUi_enableAutoTransition(void){
  oledUi.autoTransition = true;
}
void OLEDDisplayUi_disableAutoTransition(void){
  oledUi.autoTransition = false;
}
void OLEDDisplayUi_setAutoTransitionForwards(void){
  oledUi.state.frameTransitionDirection = 1;
  oledUi.lastTransitionDirection = 1;
}
void OLEDDisplayUi_setAutoTransitionBackwards(void){
  oledUi.state.frameTransitionDirection = -1;
  oledUi.lastTransitionDirection = -1;
}
void OLEDDisplayUi_setTimePerFrame(uint16_t time){
  oledUi.timePerFrame = time;
  oledUi.ticksPerFrame = oledUi.timePerFrame / oledUi.updateInterval;
}
void OLEDDisplayUi_setTimePerTransition(uint16_t time){
  oledUi.timePerTransition = time;
  oledUi.ticksPerTransition = oledUi.timePerTransition / oledUi.updateInterval;
}

// -/------ Customize indicator position and style -------\-
void OLEDDisplayUi_enableIndicator(void){
  oledUi.state.isIndicatorDrawn = true;
}

void OLEDDisplayUi_disableIndicator(void){
  oledUi.state.isIndicatorDrawn = false;
}

void OLEDDisplayUi_enableAllIndicators(void){
  oledUi.shouldDrawIndicators = true;
}

void OLEDDisplayUi_disableAllIndicators(void){
  oledUi.shouldDrawIndicators = false;
}

void OLEDDisplayUi_setIndicatorPosition(IndicatorPosition_t pos) {
  oledUi.indicatorPosition = pos;
}
void OLEDDisplayUi_setIndicatorDirection(IndicatorDirection_t dir) {
  oledUi.indicatorDirection = dir;
}
void OLEDDisplayUi_setActiveSymbol(const uint8_t* symbol) {
  oledUi.activeSymbol = symbol;
}
void OLEDDisplayUi_setInactiveSymbol(const uint8_t* symbol) {
  oledUi.inactiveSymbol = symbol;
}


// -/----- Frame settings -----\-
void OLEDDisplayUi_setFrameAnimation(AnimationDirection_t dir) {
  oledUi.frameAnimationDirection = dir;
}
void OLEDDisplayUi_setFrames(FrameCallback_t* frameFunctions, uint8_t frameCount) {
  oledUi.frameFunctions = frameFunctions;
  oledUi.frameCount     = frameCount;
  OLEDDisplayUi_resetState();
}

// -/----- Overlays ------\-
void OLEDDisplayUi_setOverlays(OverlayCallback_t* overlayFunctions, uint8_t overlayCount){
  oledUi.overlayFunctions = overlayFunctions;
  oledUi.overlayCount     = overlayCount;
}

// -/----- Loading Process -----\-

void OLEDDisplayUi_setLoadingDrawFunction(LoadingDrawFunction_t loadingDrawFunction) {
  oledUi.loadingDrawFunction = loadingDrawFunction;
}

void OLEDDisplayUi_runLoadingProcess(LoadingStage_t* stages, uint8_t stagesCount) {
  uint8_t progress = 0;
  uint8_t increment = 100 / stagesCount;

  for (uint8_t i = 0; i < stagesCount; i++) {
    OLEDDisplay_clear();
    oledUi.loadingDrawFunction(&stages[i], progress);
    OLEDDisplay_display();

    stages[i].callback();

    progress += increment;
    yield();
  }

  OLEDDisplay_clear();
  oledUi.loadingDrawFunction(&stages[stagesCount-1], progress);
  OLEDDisplay_display();

  delay(150);
}

// -/----- Manual control -----\-
void OLEDDisplayUi_nextFrame(void) {
  if (oledUi.state.frameState != IN_TRANSITION) {
    oledUi.state.manualControl = true;
    oledUi.state.frameState = IN_TRANSITION;
    oledUi.state.ticksSinceLastStateSwitch = 0;
    oledUi.lastTransitionDirection = oledUi.state.frameTransitionDirection;
    oledUi.state.frameTransitionDirection = 1;
  }
}
void OLEDDisplayUi_previousFrame(void) {
  if (oledUi.state.frameState != IN_TRANSITION) {
    oledUi.state.manualControl = true;
    oledUi.state.frameState = IN_TRANSITION;
    oledUi.state.ticksSinceLastStateSwitch = 0;
    oledUi.lastTransitionDirection = oledUi.state.frameTransitionDirection;
    oledUi.state.frameTransitionDirection = -1;
  }
}

void OLEDDisplayUi_switchToFrame(uint8_t frame) {
  if (frame >= oledUi.frameCount) return;
  oledUi.state.ticksSinceLastStateSwitch = 0;
  if (frame == oledUi.state.currentFrame) return;
  oledUi.state.frameState = FIXED;
  oledUi.state.currentFrame = frame;
  oledUi.state.isIndicatorDrawn = true;
}

void OLEDDisplayUi_transitionToFrame(uint8_t frame) {
  if (frame >= oledUi.frameCount) return;
  oledUi.state.ticksSinceLastStateSwitch = 0;
  if (frame == oledUi.state.currentFrame) return;
  oledUi.nextFrameNumber = frame;
  oledUi.lastTransitionDirection = oledUi.state.frameTransitionDirection;
  oledUi.state.manualControl = true;
  oledUi.state.frameState = IN_TRANSITION;
  oledUi.state.frameTransitionDirection = frame < oledUi.state.currentFrame ? -1 : 1;
}


// -/----- State information -----\-
OLEDDisplayUiState_t* OLEDDisplayUi_getUiState(void){
  return &oledUi.state;
}

int16_t OLEDDisplayUi_update(void){

  uint32_t frameStart = OLEDDisplayUi_get_millisec();

  int32_t timeBudget = oledUi.updateInterval - (frameStart - oledUi.state.lastUpdate);
  if ( timeBudget <= 0) {
    // Implement frame skipping to ensure time budget is kept
    if (oledUi.autoTransition && oledUi.state.lastUpdate != 0) oledUi.state.ticksSinceLastStateSwitch += ceil((double)-timeBudget / (double)oledUi.updateInterval);

    oledUi.state.lastUpdate = frameStart;
    OLEDDisplayUi_tick();
  }
  return oledUi.updateInterval - (OLEDDisplayUi_get_millisec() - frameStart);
}

static void OLEDDisplayUi_tick(void) {
  oledUi.state.ticksSinceLastStateSwitch++;

  switch (oledUi.state.frameState) {
    case IN_TRANSITION:
        if (oledUi.state.ticksSinceLastStateSwitch >= oledUi.ticksPerTransition){
          oledUi.state.frameState = FIXED;
          oledUi.state.currentFrame = OLEDDisplayUi_getNextFrameNumber();
          oledUi.state.ticksSinceLastStateSwitch = 0;
          oledUi.nextFrameNumber = -1;
        }
      break;
    case FIXED:
      // Revert manualControl
      if (oledUi.state.manualControl) {
        oledUi.state.frameTransitionDirection = oledUi.lastTransitionDirection;
        oledUi.state.manualControl = false;
      }
      if (oledUi.state.ticksSinceLastStateSwitch >= oledUi.ticksPerFrame){
          if (oledUi.autoTransition){
            oledUi.state.frameState = IN_TRANSITION;
          }
          oledUi.state.ticksSinceLastStateSwitch = 0;
      }
      break;
  }

  OLEDDisplay_clear();
  OLEDDisplayUi_drawFrame();
  if (oledUi.shouldDrawIndicators) {
    OLEDDisplayUi_drawIndicator();
  }
  OLEDDisplayUi_drawOverlays();
  OLEDDisplay_display();
}

static void OLEDDisplayUi_resetState(void) {
  oledUi.state.lastUpdate = 0;
  oledUi.state.ticksSinceLastStateSwitch = 0;
  oledUi.state.frameState = FIXED;
  oledUi.state.currentFrame = 0;
  oledUi.state.isIndicatorDrawn = true;
}

static void OLEDDisplayUi_drawFrame(void){
  switch (oledUi.state.frameState){
     case IN_TRANSITION: {
       float progress = 0.f;
       if (oledUi.ticksPerTransition > 0u) {
         progress = (float) oledUi.state.ticksSinceLastStateSwitch / (float) oledUi.ticksPerTransition;
       }
       int16_t x = 0, y = 0, x1 = 0, y1 = 0;
       switch(oledUi.frameAnimationDirection){
        case SLIDE_LEFT:
          x = -OLEDDisplay_width() * progress;
          y = 0;
          x1 = x + OLEDDisplay_width();
          y1 = 0;
          break;
        case SLIDE_RIGHT:
          x = OLEDDisplay_width() * progress;
          y = 0;
          x1 = x - OLEDDisplay_width();
          y1 = 0;
          break;
        case SLIDE_UP:
          x = 0;
          y = -OLEDDisplay_height() * progress;
          x1 = 0;
          y1 = y + OLEDDisplay_height();
          break;
        case SLIDE_DOWN:
        default:
          x = 0;
          y = OLEDDisplay_height() * progress;
          x1 = 0;
          y1 = y - OLEDDisplay_height();
          break;
       }

       // Invert animation if direction is reversed.
       int8_t dir = oledUi.state.frameTransitionDirection >= 0 ? 1 : -1;
       x *= dir; y *= dir; x1 *= dir; y1 *= dir;

       bool drawnCurrentFrame;


       // Probe each frameFunction for the indicator drawn state
       OLEDDisplayUi_enableIndicator();
       (oledUi.frameFunctions[oledUi.state.currentFrame])(&oledUi.state, x, y);
       drawnCurrentFrame = oledUi.state.isIndicatorDrawn;

       OLEDDisplayUi_enableIndicator();
       (oledUi.frameFunctions[OLEDDisplayUi_getNextFrameNumber()])(&oledUi.state, x1, y1);

       // Build up the indicatorDrawState
       if (drawnCurrentFrame && !oledUi.state.isIndicatorDrawn) {
         // Drawn now but not next
         oledUi.indicatorDrawState = 2;
       } else if (!drawnCurrentFrame && oledUi.state.isIndicatorDrawn) {
         // Not drawn now but next
         oledUi.indicatorDrawState = 1;
       } else if (!drawnCurrentFrame && !oledUi.state.isIndicatorDrawn) {
         // Not drawn in both frames
         oledUi.indicatorDrawState = 3;
       }

       // If the indicator isn't draw in the current frame
       // reflect it in state.isIndicatorDrawn
       if (!drawnCurrentFrame) oledUi.state.isIndicatorDrawn = false;

       break;
     }
     case FIXED:
      // Always assume that the indicator is drawn!
      // And set indicatorDrawState to "not known yet"
      oledUi.indicatorDrawState = 0;
      OLEDDisplayUi_enableIndicator();
      (oledUi.frameFunctions[oledUi.state.currentFrame])(&oledUi.state, 0, 0);
      break;
  }
}

static void OLEDDisplayUi_drawIndicator(void) {

    // Only draw if the indicator is invisible
    // for both frames or
    // the indiactor is shown and we are IN_TRANSITION
    if (oledUi.indicatorDrawState == 3 || (!oledUi.state.isIndicatorDrawn && oledUi.state.frameState != IN_TRANSITION)) {
      return;
    }

    uint8_t posOfHighlightFrame = 0;
    float indicatorFadeProgress = 0;

    // if the indicator needs to be slided in we want to
    // highlight the next frame in the transition
    uint8_t frameToHighlight = oledUi.indicatorDrawState == 1 ? OLEDDisplayUi_getNextFrameNumber() : oledUi.state.currentFrame;

    // Calculate the frame that needs to be highlighted
    // based on the Direction the indiactor is drawn
    switch (oledUi.indicatorDirection){
      case LEFT_RIGHT:
        posOfHighlightFrame = frameToHighlight;
        break;
      case RIGHT_LEFT:
      default:
        posOfHighlightFrame = oledUi.frameCount - frameToHighlight;
        break;
    }

    switch (oledUi.indicatorDrawState) {
      case 1: // Indicator was not drawn in this frame but will be in next
        // Slide IN
        indicatorFadeProgress = 1 - ((float) oledUi.state.ticksSinceLastStateSwitch / (float) oledUi.ticksPerTransition);
        break;
      case 2: // Indicator was drawn in this frame but not in next
        // Slide OUT
        indicatorFadeProgress = ((float) oledUi.state.ticksSinceLastStateSwitch / (float) oledUi.ticksPerTransition);
        break;
    }

    //Space between indicators - reduce for small screen sizes
    uint16_t indicatorSpacing = 12;
    if (OLEDDisplay_getHeight() < 64 && (oledUi.indicatorPosition == RIGHT || oledUi.indicatorPosition == LEFT)) {
      indicatorSpacing = 6;
    }

    uint16_t frameStartPos = (indicatorSpacing * oledUi.frameCount / 2);
    const uint8_t *image;

    uint16_t x = 0,y = 0;


    for (uint8_t i = 0; i < oledUi.frameCount; i++) {

      switch (oledUi.indicatorPosition){
        case TOP:
          y = 0 - (8 * indicatorFadeProgress);
          x = (OLEDDisplay_width() / 2) - frameStartPos + 12 * i;
          break;
        case BOTTOM:
          y = (OLEDDisplay_height() - 8) + (8 * indicatorFadeProgress);
          x = (OLEDDisplay_width() / 2) - frameStartPos + 12 * i;
          break;
        case RIGHT:
          x = (OLEDDisplay_width() - 8) + (8 * indicatorFadeProgress);
          y = (OLEDDisplay_height() / 2) - frameStartPos + 2 + 12 * i;
          break;
        case LEFT:
        default:
          x = 0 - (8 * indicatorFadeProgress);
          y = (OLEDDisplay_height() / 2) - frameStartPos + 2 + indicatorSpacing * i;
          break;
      }

      if (posOfHighlightFrame == i) {
         image = oledUi.activeSymbol;
      } else {
         image = oledUi.inactiveSymbol;
      }

      OLEDDisplay_drawFastImage(x, y, 8, 8, image);
    }
}

static void OLEDDisplayUi_drawOverlays(void) {
 for (uint8_t i=0;i<oledUi.overlayCount;i++){
    (oledUi.overlayFunctions[i])(&oledUi.state);
 }
}

static uint8_t OLEDDisplayUi_getNextFrameNumber(void){
  if (oledUi.nextFrameNumber != -1) return oledUi.nextFrameNumber;
  return (oledUi.state.currentFrame + oledUi.frameCount + oledUi.state.frameTransitionDirection) % oledUi.frameCount;
}
