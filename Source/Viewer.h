// Polyspectral — what a window shows: every track's curve, aligned in time
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Each open window has a Viewer. About 30 times a second it reads the new frames of every Feed
// in the Hub and, with this window's own settings, averages them, deharmonizes, smooths and
// tilts them, and finds the collisions.
//
// REAPER (and other hosts) may process each track ahead of time, and not all by the same amount.
// So that the curves compare the same moment, while the transport plays the Viewer only takes
// frames up to the latest position that every playing track has reached.

#pragma once

#include "Hub.h"
#include "Parameters.h"

namespace polyspectral
{

struct ViewSettings
{
    float responseMs = 300.0f;
    bool infinite = false, freeze = false, normalize = false, peaks = false, notes = true;
    int smoothing = 2;
    float tilt = 3.0f;
    float deharm = 0.0f;          // 0..1
    float toleranceCents = 25.0f;
    int harmonics = 32;
    int collisionMode = 1;        // 0 off, 1 this track, 2 any two
    float threshold = -60.0f, closeness = 9.0f;

    bool sameShape (const ViewSettings& o) const
    {
        return smoothing == o.smoothing && juce::exactlyEqual (tilt, o.tilt) && juce::exactlyEqual (deharm, o.deharm)
            && juce::exactlyEqual (toleranceCents, o.toleranceCents)
            && harmonics == o.harmonics && normalize == o.normalize && notes == o.notes;
    }
};

struct Fundamental { double freq; float db; int harmonics; };

struct TrackView
{
    int id = 0;
    Identity identity;
    bool visible = true;
    bool active = false;                 // frames arrived in the last two seconds
    double sampleRate = 48000.0;
    std::vector<float> average = std::vector<float> ((size_t) numBins, 0.0f);
    std::int64_t frames = 0;             // averaged so far
    std::int64_t lastSeq = -1;
    double lastWall = 0.0;
    std::vector<float> curve;            // what is drawn (dB on the grid)
    std::vector<float> level;            // tilted but not normalized: used for collisions
    std::vector<float> peak;             // highest drawn value reached
    float momentary = silenceDb, shortTerm = silenceDb, peakDb = silenceDb, heldPeakDb = silenceDb;
    float collision = 0.0f;              // with the track in focus, 0..1 (relative to the strongest)
    std::vector<Fundamental> fundamentals;
    bool changed = true;
};

class Viewer
{
public:
    Viewer();

    void setOwnId (int id) { ownId = id; if (focusId == 0) focusId = id; }
    int getOwnId() const { return ownId; }
    void setFocus (int id) { focusId = id; }
    int getFocus() const { return focusId; }
    void toggleVisible (int id);
    void clearPeaks();

    void update (const Hub&, const ViewSettings&);
    void update (const std::vector<std::shared_ptr<Feed>>&, const ViewSettings&);

    const LogGrid& grid() const { return logGrid; }
    const std::vector<TrackView>& tracks() const { return list; }
    const std::vector<CollisionPoint>& collisions() const { return hits; }   // indices into tracks()
    int focusIndex() const;

private:
    void consume (TrackView&, const Feed&, const ViewSettings&, bool aligned, std::int64_t until, double now);
    void shape (TrackView&, const ViewSettings&, bool isFocus);

    LogGrid logGrid;
    std::vector<TrackView> list;
    std::vector<CollisionPoint> hits;
    std::vector<float> pairs, work;
    ViewSettings last;
    bool firstUpdate = true;
    int ownId = 0, focusId = 0, shapedFocus = -1;
};

} // namespace polyspectral
