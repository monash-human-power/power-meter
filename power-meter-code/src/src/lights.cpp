/**
 * @file lights.cpp
 * @author Jotham Gates
 * @brief Displays a fancy Christmas light pattern.
 * @version 0.0.0
 * @date 2025-12-14
 *
 * @copyright Copyright (c) 2025
 *
 */
#include "lights.h"
#include "power_meter.h"
#include "rear_wheel_link.h"
extern SemaphoreHandle_t serialMutex, ledWiFiMutex;
extern PowerMeter powerMeter;
extern portMUX_TYPE spinlock;

LedMatrix christmasLeds;

#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
// Generated using svg and jupyter notebook.
uint16_t angles[NUM_LEDS] = {
    35665, 39022, 39799, 40043, 40291, 40564, 42027, 43664, 45335,
    46014, 46238, 46688, 47480, 49468, 46733, 49332, 49952, 50415,
    50796, 50984, 52209, 53751, 55403, 56205, 56291, 56605, 57314,
    58156, 59902, 59127, 60080, 60629, 61062, 61308, 0, 1674,
    3329, 4442, 4728, 4844, 5221, 6515, 6876, 7804, 8881,
    8926, 9261, 9333, 10559, 12223, 13571, 14805, 15054, 15305,
    15802, 16940, 21905, 16629, 18430, 18932, 19316, 19782, 19929,
    21493, 23156, 24760, 25235, 25308, 25667, 26685, 28948, 25419,
    28418, 29354, 29794, 30043, 30266, 31773, 33445, 35110, 35636,
    35727, 36237, 36791, 38946, 36220, 37249, 39925, 43985, 48104,
    52542, 56852, 60745, 2480, 6630, 10869, 14817, 18596, 22535,
    25674};

uint16_t radii[NUM_LEDS] = {
    9779, 18919, 29583, 40273, 50193, 60948, 62784, 63174, 62970,
    54395, 43935, 33483, 22963, 12574, 8030, 18278, 28611, 39374,
    49365, 60310, 63502, 63657, 64144, 57434, 47279, 36498, 26533,
    15714, 6676, 15529, 25923, 36327, 46690, 57044, 62571, 62229,
    61501, 56820, 46651, 36361, 25842, 15107, 6844, 16116, 25897,
    36185, 46670, 56653, 61040, 61694, 60914, 56517, 46701, 36780,
    26529, 16165, 7052, 11406, 20850, 30564, 40487, 50328, 60438,
    60769, 60795, 60359, 51183, 41058, 31378, 21166, 10877, 8522,
    18562, 28899, 39117, 49491, 58836, 62078, 61868, 61622, 52533,
    42389, 32314, 22102, 11617, 8848, 19858, 23873, 22112, 23744,
    23215, 24260, 23653, 24239, 23272, 23749, 24136, 24259, 25401,
    26825};
#else
uint16_t angles[NUM_LEDS] = {
    62075, 1405, 1774, 2151, 2526, 4066, 5719, 7370, 7718,
    8149, 8749, 9959, 12170, 9647, 11160, 11737, 12290, 12451,
    14871, 16558, 17908, 18108, 18387, 18878, 20138, 20434, 20646,
    21869, 22520, 22836, 23071, 24230, 25942, 27611, 28369, 28649,
    28921, 29606, 31605, 32991, 30243, 31533, 32546, 33035, 33356,
    34066, 35766, 37395, 38876, 39037, 39377, 39992, 41223, 41760,
    41094, 42526, 43012, 43593, 43788, 44839, 46581, 48263, 49166,
    49356, 49915, 50716, 52130, 50908, 51605, 53100, 53707, 54101,
    54148, 55595, 57268, 58939, 59727, 59977, 60489, 61073, 1269,
    7509, 9846, 8146, 5180, 2445, 148, 58905, 54985, 53023,
    50335, 47753, 45229, 43054, 41252, 39068, 36333, 33394};

uint16_t radii[NUM_LEDS] = {
    17930, 28923, 39205, 50118, 60183, 63926, 63769, 60963, 51050,
    40569, 29798, 19510, 9355, 14803, 25206, 35549, 45972, 56141,
    62383, 63042, 58956, 48857, 38719, 28044, 18182, 9086, 16583,
    26776, 36737, 46855, 56864, 61559, 60605, 60529, 53521, 43871,
    33658, 23694, 14096, 7699, 14174, 24120, 33896, 43612, 53645,
    60774, 60216, 60718, 57206, 47564, 37444, 27300, 17398, 8576,
    16683, 26453, 36672, 46845, 56867, 61728, 61796, 61996, 56256,
    45872, 35855, 25619, 15305, 7895, 17185, 27673, 37596, 47782,
    58563, 63261, 63400, 63419, 55376, 44582, 33809, 23539, 13385,
    11731, 19760, 30268, 34261, 36681, 31013, 27008, 27700, 35736,
    37718, 40812, 40318, 36506, 27881, 34635, 35695, 32190};
#endif

CRGB leds[NUM_LEDS];

void LedPatternBase::update(float position, float velocity)
{
    uint32_t now = millis();
    // LOGD("LED", "Pos: %f", position);
    for (uint8_t i = 0; i < NUM_LEDS; i++)
    {
        LedPosition pos;
        m_transform(i, position, pos);
        m_updateLed(i, pos, velocity, now);
    }
}

void LedPatternBase::m_transform(uint8_t index, float angleOffset, LedPosition &position)
{
    uint32_t scaledAngle = angleOffset / (2 * PI) * ((1 << 16) - 1);
    position.angle = angles[index] + scaledAngle; // This will wrap around as needed.
    // position.angle = angles[index];
    position.radii = radii[index];
    position.x = (cos16(position.angle) * (position.radii - 1)) >> 16;
    position.y = (sin16(position.angle) * (position.radii - 1)) >> 16;
}

inline uint8_t LedPatternBase::m_pulsedSine(uint8_t index)
{
    return index < 128 ? 255 : cos8(2 * (index - 128));
}

CRGBPalette16 rainbowPalete = RainbowColors_p;
CRGBPalette16 rainbowStripePalete = RainbowStripeColors_p;

void RadialLedPattern::m_updateLed(uint8_t index, LedPosition &position, float velocity, uint32_t time)
{
    // leds[index] = ColorFromPalette(currentPalete, (position.y >> 8) + index);
    leds[index] = ColorFromPalette(rainbowPalete, (position.radii >> 8) + (time * 255L / 3000L));
}

void RedGreenWedges::m_updateLed(uint8_t index, LedPosition &position, float velocity, uint32_t time)
{
    const uint16_t segments = 8;
    uint16_t segment = position.angle / ((1 << 16) / segments);
    uint8_t brightness = m_pulsedSine((time * 255L / 3000L - (position.radii >> 8))); // * (abs(velocity)/28 + 1));
    // uint8_t brightness = m_pulsedSine((time * 255L / 3000L) * (abs(velocity) / 10 + 1) - (position.radii >> 8)); // * (abs(velocity)/28 + 1));
    int32_t thresholdRadii = (uint32_t)abs(velocity) * 2293L;
    if ((int32_t)position.radii > thresholdRadii)
    {
        // Normal red and green.
        if (segment & 0x1)
        {
            // Odd segments.
            leds[index] = CRGB(0, brightness, 0);
        }
        else
        {
            leds[index] = CRGB(brightness, 0, 0);
        }
    }
    else if ((int32_t)position.radii > thresholdRadii - 3000)
    {
        // White line.
        leds[index] = CRGB(brightness, brightness, brightness);
    }
    else
    {
        // Blue and red
        if (segment & 0x1)
        {
            // Odd segments.
            leds[index] = CRGB(brightness, 0, 0);
        }
        else
        {
            leds[index] = CRGB(0, 0, brightness);
        }
    }
}

void YelloPurpleWedges::m_updateLed(uint8_t index, LedPosition &position, float velocity, uint32_t time)
{
    const uint16_t segments = 8;
    uint16_t segment = position.angle / ((1 << 16) / segments);
    uint8_t brightness = m_pulsedSine((time * 255L / 3000L - (position.radii >> 8))); // * (abs(velocity)/28 + 1));
    // uint8_t brightness = m_pulsedSine((time * 255L / 3000L) * (abs(velocity) / 10 + 1) - (position.radii >> 8)); // * (abs(velocity)/28 + 1));
    int32_t thresholdRadii = (uint32_t)abs(velocity) * 2293L;
    if ((int32_t)position.radii > thresholdRadii)
    {
        // Normal red and green.
        if (segment & 0x1)
        {
            // Odd segments.
            leds[index] = CRGB(brightness, brightness, 0);
        }
        else
        {
            leds[index] = CRGB(brightness, 0, brightness);
        }
    }
    else if ((int32_t)position.radii > thresholdRadii - 3000)
    {
        // White line.
        leds[index] = CRGB(brightness, brightness, brightness);
    }
    else
    {
        // Blue and red
        if (segment & 0x1)
        {
            // Odd segments.
            leds[index] = CRGB(brightness, 0, 0);
        }
        else
        {
            leds[index] = CRGB(0, 0, brightness);
        }
    }
}

void LedMatrix::begin()
{
    delay(2000);
    // LOGI("LED", "Getting driver info.");
    // fl::span<const fl::DriverInfo> drivers = FastLED.getDriverInfos();
    // for (const fl::DriverInfo &driver : drivers)
    // {
    //     LOGI("LED", "%s: priority=%d enabled=%d", driver.name, driver.priority, driver.enabled);
    // }
    // LOGI("LED", "Info done.");
    // FastLED.setExclusiveDriver(fl::Bus::);

    // tell FastLED about the LED strip configuration
    FastLED.addLeds<LED_TYPE, PIN_LEDS, COLOR_ORDER>(leds, NUM_LEDS);

    // set master brightness control
    FastLED.setBrightness(BRIGHTNESS);
}

void LedMatrix::update()
{
    // xSemaphoreTake(ledWiFiMutex, portMAX_DELAY);
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    taskENTER_CRITICAL(&spinlock);
    Matrix<2, 1, float> state = powerMeter.imuManager.kalman.getState();
    taskEXIT_CRITICAL(&spinlock);
    patterns[activePattern]->update(state(0, 0), state(1, 0));
#else
    RearWheelLink::LinkData state;
    RearWheelLink::extrapolateData(state);
    patterns[activePattern]->update(state.position, state.velocity);
#endif
    FastLED.show();
    // xSemaphoreGive(ledWiFiMutex);

    // Move to the next pattern if needed.
    uint32_t now = millis();
    taskENTER_CRITICAL(&spinlock);
    if (now - m_lastUpdateTime >= PATTERN_DISPLAY_TIME)
    {
        m_lastUpdateTime = now;
        if (++activePattern == NUM_PATTERNS)
        {
            activePattern = 0;
        }
    }
    taskEXIT_CRITICAL(&spinlock);
}

void LedMatrix::setPattern(int pattern)
{
    uint32_t now = millis();
    taskENTER_CRITICAL(&spinlock);
    activePattern = pattern;
    m_lastUpdateTime = now;
    taskEXIT_CRITICAL(&spinlock);
}

void taskChristmasLeds(void *pvParameters)
{
    LOGD("Christmas", "Starting the Christmas lights task");
    // LineSegment starSegments[] = {
    //     // LineSegment(0, 0, 1, 32767, true)};
    //     LineSegment(0, -32768, 2, 8509, true),
    //     LineSegment(8509, -11712, 0, 32767, true),
    //     LineSegment(32767, -11712, -1, 13768, false),
    //     LineSegment(13768, 4473, 3, 22278, true),
    //     LineSegment(22278, 30662, 1, 0, false),
    //     LineSegment(0, 14477, -1, -22277, false),
    //     LineSegment(-22277, 30662, -3, -13767, true),
    //     LineSegment(-13767, 4473, 1, -32768, false),
    //     LineSegment(-32768, -11712, 0, -8508, true),
    //     LineSegment(-8508, -11712, -2, 1, true)};
    // LedShape star = LedShape(starSegments, sizeof(starSegments) / sizeof(LineSegment));
    // YellowShape starPattern(star);
    YelloPurpleWedges patternYPWedges;
    christmasLeds.patterns[0] = &patternYPWedges;
    DiagonalPattern diagonalPattern;
    christmasLeds.patterns[1] = &diagonalPattern;
    RedGreenWedges patternWedges;
    christmasLeds.patterns[2] = &patternWedges;
    RadialLedPattern patternVerticalRainbow;
    christmasLeds.patterns[3] = &patternVerticalRainbow;

    christmasLeds.begin();
    while (true)
    {
        christmasLeds.update();
        delay(1); // Wait a little while.
    }
}

const PointInside LineSegment::isInside(const LedPosition &position) const
{
    if (position.x < x0 || position.x > x1)
    {
        // This section isn't relevent.
        return PointInside::IRRELEVENT;
    }
    else if (position.y > (uint32_t)m * (position.x - x0) + y0)
    {
        // We are above the line.
        return includeAbove ? PointInside::INSIDE : PointInside::OUTSIDE;
    }
    else
    {
        // We are below the line.
        includeAbove ? PointInside::OUTSIDE : PointInside::INSIDE;
    }
}

bool LedShape::isInShape(const LedPosition &position) const
{
    bool result = true;
    bool anyRelevent = false;
    for (uint8_t i = 0; i < m_segmentCount; i++)
    {
        PointInside lineResult = m_segments[i].isInside(position);
        if (lineResult != PointInside::IRRELEVENT)
        {
            anyRelevent = true;
            result &= lineResult == PointInside::INSIDE;
        }
    }
    result &= anyRelevent;
    // LOGV("S", "%d,%d: %d", position.x, position.y, result);
    return result;
}

void ShapePattern::m_updateLed(uint8_t index, LedPosition &position, float velocity, uint32_t time)
{
    if (m_shape.isInShape(position))
    {
        leds[index] = m_insideUpdate(index, position, velocity, time);
    }
    else
    {
        leds[index] = m_outsideUpdate(index, position, velocity, time);
    }
}

CRGB ShapePattern::m_outsideUpdate(uint8_t index, LedPosition &position, float velocity, uint32_t time)
{
    // Return black by default.
    return CRGB(0, 0, 0);
}

CRGB YellowShape::m_insideUpdate(uint8_t index, LedPosition &position, float velocity, uint32_t time)
{
    return CRGB(128, 128, 0);
}

void DiagonalPattern::m_updateLed(uint8_t index, LedPosition &position, float velocity, uint32_t time)
{
    // uint8_t brightness = m_pulsedSine((time * 255L / 3000L) * (abs(velocity) / 10 + 1) - (position.radii >> 8));
    uint8_t brightness = m_pulsedSine((time * 255L / 3000L) - (position.radii >> 8));
    leds[index] = ColorFromPalette(rainbowPalete, (position.x >> 8) + (position.y >> 8), brightness); // + (time * 255L / 2000L)));
    // uint8_t red = 0;
    // uint8_t green = 0;
    // uint8_t blue = 0;
    // if (position.x > 0)
    // {
    //     red = 255;
    // }
    // else
    // {
    //     green = 255;
    // }
    // if (position.y > 0)
    // {
    //     blue = 255;
    // }
    // leds[index] = CRGB(red, green, blue);
}
