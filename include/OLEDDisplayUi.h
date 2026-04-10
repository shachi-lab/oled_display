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
#ifndef _OLEDDISPLAYUI_H_
#define _OLEDDISPLAYUI_H_

#include "OLEDDisplay.h"

//#define DEBUG_OLEDDISPLAYUI(...) Serial.printf( __VA_ARGS__ )

#ifndef DEBUG_OLEDDISPLAYUI
#define DEBUG_OLEDDISPLAYUI(...)
#endif

typedef enum {
  SLIDE_UP,
  SLIDE_DOWN,
  SLIDE_LEFT,
  SLIDE_RIGHT
} AnimationDirection_t;

typedef enum {
  TOP,
  RIGHT,
  BOTTOM,
  LEFT
} IndicatorPosition_t;

typedef enum {
  LEFT_RIGHT,
  RIGHT_LEFT
} IndicatorDirection_t;

typedef enum {
  IN_TRANSITION,
  FIXED
} FrameState_t;

// Structure of the UiState
typedef struct {
  uint64_t      lastUpdate;
  uint16_t      ticksSinceLastStateSwitch;

  FrameState_t  frameState;
  uint8_t       currentFrame;

  bool          isIndicatorDrawn;

  // Normal = 1, Inverse = -1;
  int8_t        frameTransitionDirection;

  bool          manualControl;

  // Custom data that can be used by the user
  void*         userData;
} OLEDDisplayUiState_t;

// Structure of a loading stage
typedef struct {
  const char*   process;
  void (*callback)(void);
} LoadingStage_t;

typedef void (*FrameCallback_t)(OLEDDisplayUiState_t* state, int16_t x, int16_t y);
typedef void (*OverlayCallback_t)(OLEDDisplayUiState_t* state);
typedef void (*LoadingDrawFunction_t)(LoadingStage_t* stage, uint8_t progress);

//  OLEDDisplayUi(OLEDDisplay *display);

    /**
     * Initialise the display
     */
    void OLEDDisplayUi_init(OLEDDisplay_t *display);

    /**
     * Configure the internal used target FPS
     */
    void OLEDDisplayUi_setTargetFPS(uint8_t fps);

    // Automatic Control
    /**
     * Enable automatic transition to next frame after the some time can be configured with `setTimePerFrame` and `setTimePerTransition`.
     */
    void OLEDDisplayUi_enableAutoTransition(void);

    /**
     * Disable automatic transition to next frame.
     */
    void OLEDDisplayUi_disableAutoTransition(void);

    /**
     * Set the direction if the automatic transitioning
     */
    void OLEDDisplayUi_setAutoTransitionForwards(void);
    void OLEDDisplayUi_setAutoTransitionBackwards(void);

    /**
     *  Set the approximate time a frame is displayed
     */
    void OLEDDisplayUi_setTimePerFrame(uint16_t time);

    /**
     * Set the approximate time a transition will take
     */
    void OLEDDisplayUi_setTimePerTransition(uint16_t time);

    // Customize indicator position and style

    /**
     * Draw the indicator.
     * This is the defaut state for all frames if
     * the indicator was hidden on the previous frame
     * it will be slided in.
     */
    void OLEDDisplayUi_enableIndicator(void);

    /**
     * Don't draw the indicator.
     * This will slide out the indicator
     * when transitioning to the next frame.
     */
    void OLEDDisplayUi_disableIndicator(void);

    /**
     * Enable drawing of indicators
     */
    void OLEDDisplayUi_enableAllIndicators(void);

    /**
     * Disable draw of indicators.
     */
    void OLEDDisplayUi_disableAllIndicators(void);

    /**
     * Set the position of the indicator bar.
     */
    void OLEDDisplayUi_setIndicatorPosition(IndicatorPosition_t pos);

    /**
     * Set the direction of the indicator bar. Defining the order of frames ASCENDING / DESCENDING
     */
    void OLEDDisplayUi_setIndicatorDirection(IndicatorDirection_t dir);

    /**
     * Set the symbol to indicate an active frame in the indicator bar.
     */
    void OLEDDisplayUi_setActiveSymbol(const uint8_t* symbol);

    /**
     * Set the symbol to indicate an inactive frame in the indicator bar.
     */
    void OLEDDisplayUi_setInactiveSymbol(const uint8_t* symbol);


    // Frame settings

    /**
     * Configure what animation is used to transition from one frame to another
     */
    void OLEDDisplayUi_setFrameAnimation(AnimationDirection_t dir);

    /**
     * Add frame drawing functions
     */
    void OLEDDisplayUi_setFrames(FrameCallback_t* frameFunctions, uint8_t frameCount);

    // Overlay

    /**
     * Add overlays drawing functions that are draw independent of the Frames
     */
    void OLEDDisplayUi_setOverlays(OverlayCallback_t* overlayFunctions, uint8_t overlayCount);


    // Loading animation
    /**
     * Set the function that will draw each step
     * in the loading animation
     */
    void OLEDDisplayUi_setLoadingDrawFunction(LoadingDrawFunction_t loadingFunction);


    /**
     * Run the loading process
     */
    void OLEDDisplayUi_runLoadingProcess(LoadingStage_t* stages, uint8_t stagesCount);


    // Manual Control
    void OLEDDisplayUi_nextFrame(void);
    void OLEDDisplayUi_previousFrame(void);

    /**
     * Switch without transition to frame `frame`.
     */
    void OLEDDisplayUi_switchToFrame(uint8_t frame);

    /**
     * Transition to frame `frame`, when the `frame` number is bigger than the current
     * frame the forward animation will be used, otherwise the backwards animation is used.
     */
    void OLEDDisplayUi_transitionToFrame(uint8_t frame);

    // State Info
    OLEDDisplayUiState_t* OLEDDisplayUi_getUiState(void);

    int16_t OLEDDisplayUi_update(void);

#endif
