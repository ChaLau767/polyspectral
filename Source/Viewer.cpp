// Polyspectral — what a window shows: every track's curve, aligned in time
// Copyright (C) 2026 Lautaro Martín Vieyra
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "Viewer.h"

namespace polyspectral
{

static constexpr int gridPoints = 720;

Viewer::Viewer()
{
    logGrid.build (gridPoints, 20.0, 20000.0);
}

void Viewer::toggleVisible (int id)
{
    for (auto& t : list) if (t.id == id) t.visible = ! t.visible;
}

void Viewer::clearPeaks()
{
    for (auto& t : list) std::fill (t.peak.begin(), t.peak.end(), silenceDb);
}

int Viewer::focusIndex() const
{
    for (size_t i = 0; i < list.size(); ++i) if (list[i].id == focusId) return (int) i;
    return -1;
}

void Viewer::update (const Hub& hub, const ViewSettings& s)
{
    update (hub.feeds(), s);
}

void Viewer::update (const std::vector<std::shared_ptr<Feed>>& feeds, const ViewSettings& s)
{
    const double now = juce::Time::getMillisecondCounterHiRes();

    // the tracks follow the feeds, keeping what each one had
    std::vector<TrackView> next;
    next.reserve (feeds.size());
    for (auto& f : feeds)
    {
        auto it = std::find_if (list.begin(), list.end(), [&] (const TrackView& t) { return t.id == f->id; });
        if (it != list.end()) next.push_back (std::move (*it));
        else { TrackView t; t.id = f->id; next.push_back (std::move (t)); }
        next.back().identity = f->identity();
    }
    list = std::move (next);
    if (focusIndex() < 0) focusId = ownId;

    const bool reshape = firstUpdate || ! s.sameShape (last) || focusId != shapedFocus;   // the notes follow the focus
    shapedFocus = focusId;
    if (s.infinite != last.infinite || firstUpdate)
        for (auto& t : list) t.frames = 0;   // the infinite average starts now
    firstUpdate = false;
    last = s;

    if (! s.freeze)
    {
        // the latest timeline position that every playing track has reached
        std::int64_t until = std::numeric_limits<std::int64_t>::max();
        bool aligned = false;
        for (auto& f : feeds)
        {
            std::int64_t pos; double wall;
            if (! f->frameInfo (f->latestSeq(), pos, wall)) continue;
            if (pos >= 0 && now - wall < 400.0) { until = std::min (until, pos); aligned = true; }
        }
        for (size_t i = 0; i < list.size(); ++i)
            consume (list[i], *feeds[i], s, aligned, until, now);
    }

    const int focus = focusIndex();
    for (size_t i = 0; i < list.size(); ++i)
    {
        auto& t = list[i];
        t.active = now - t.lastWall < 2000.0;
        if (t.changed || reshape) shape (t, s, (int) i == focus);
        t.changed = false;
        t.heldPeakDb = std::max (t.peakDb, t.heldPeakDb - 0.4f);
    }

    // collisions among the visible tracks
    std::vector<const float*> curves;
    std::vector<int> index;
    for (size_t i = 0; i < list.size(); ++i)
        if (list[i].visible && ! list[i].level.empty() && list[i].frames > 0) { curves.push_back (list[i].level.data()); index.push_back ((int) i); }
    int focusVisible = -1;
    for (size_t k = 0; k < index.size(); ++k) if (index[k] == focus) focusVisible = (int) k;

    hits.assign ((size_t) gridPoints, {});
    for (auto& t : list) t.collision = 0.0f;
    if (s.collisionMode == 0 || curves.size() < 2 || (s.collisionMode == 1 && focusVisible < 0)) return;

    CollisionSettings cs { s.threshold, s.closeness };
    findCollisions (curves, gridPoints, cs, s.collisionMode == 1 ? focusVisible : -1, hits, &pairs);
    for (auto& h : hits)
    {
        if (h.a >= 0) h.a = index[(size_t) h.a];
        if (h.b >= 0) h.b = index[(size_t) h.b];
    }
    if (focusVisible >= 0)
    {
        const int n = (int) curves.size();
        float strongest = 0.0f;
        for (int j = 0; j < n; ++j) strongest = std::max (strongest, pairs[(size_t) (focusVisible * n + j)]);
        if (strongest > 0.0f)
            for (int j = 0; j < n; ++j)
                list[(size_t) index[(size_t) j]].collision = pairs[(size_t) (focusVisible * n + j)] / strongest;
    }
}

void Viewer::consume (TrackView& t, const Feed& feed, const ViewSettings& s, bool aligned, std::int64_t until, double now)
{
    const auto latest = feed.latestSeq();
    if (latest < 0) return;
    if (t.lastSeq < feed.oldestSeq() - 1) t.lastSeq = feed.oldestSeq() - 1;   // fell behind: skip ahead

    Frame frame;
    for (auto seq = t.lastSeq + 1; seq <= latest; ++seq)
    {
        std::int64_t pos; double wall;
        if (! feed.frameInfo (seq, pos, wall)) { t.lastSeq = seq; continue; }
        // wait for the other tracks, unless this frame is from a stop, a jump, or getting old
        if (aligned && pos >= 0 && pos > until && now - wall < 350.0) break;
        if (! feed.readFrame (seq, frame)) { t.lastSeq = seq; continue; }
        t.lastSeq = seq;
        t.lastWall = frame.wallTime;
        t.sampleRate = frame.sampleRate;
        t.momentary = frame.momentary;
        t.shortTerm = frame.shortTerm;
        t.peakDb = frame.peakDb;

        if (s.infinite)
        {
            const float w = 1.0f / (float) (t.frames + 1);
            for (int k = 0; k < numBins; ++k) t.average[(size_t) k] += (frame.power[(size_t) k] - t.average[(size_t) k]) * w;
        }
        else
        {
            const double hopSeconds = hopSize / frame.sampleRate;
            const float a = t.frames == 0 ? 1.0f : (float) (1.0 - std::exp (-hopSeconds / (s.responseMs * 0.001)));
            for (int k = 0; k < numBins; ++k) t.average[(size_t) k] += (frame.power[(size_t) k] - t.average[(size_t) k]) * a;
        }
        ++t.frames;
        t.changed = true;
    }
}

void Viewer::shape (TrackView& t, const ViewSettings& s, bool isFocus)
{
    t.curve.resize ((size_t) gridPoints);
    t.level.resize ((size_t) gridPoints);
    if (t.peak.size() != (size_t) gridPoints) t.peak.assign ((size_t) gridPoints, silenceDb);
    if (t.frames == 0) { std::fill (t.curve.begin(), t.curve.end(), silenceDb); std::fill (t.level.begin(), t.level.end(), silenceDb); return; }

    const double binHz = t.sampleRate / fftSize;
    const bool needPeaks = s.deharm > 0.0f || (isFocus && s.notes);
    const float* source = t.average.data();
    t.fundamentals.clear();
    if (needPeaks)
    {
        work = t.average;
        DeharmSettings d;
        d.amount = s.deharm;
        d.toleranceCents = s.toleranceCents;
        d.maxHarmonic = s.harmonics;
        const auto peaks = deharmonize (work, binHz, d);
        if (s.deharm > 0.0f) source = work.data();
        if (isFocus && s.notes)
        {
            for (const auto& p : peaks)
                if (p.harmonics > 0) t.fundamentals.push_back ({ p.freq, p.db, p.harmonics });
            std::sort (t.fundamentals.begin(), t.fundamentals.end(), [] (const Fundamental& a, const Fundamental& b) { return a.db > b.db; });
            if (t.fundamentals.size() > 8) t.fundamentals.resize (8);
        }
    }

    logGrid.map (source, numBins, binHz, smoothingOctaves (s.smoothing), t.level.data());
    float top = silenceDb;
    for (int i = 0; i < gridPoints; ++i)
    {
        auto& v = t.level[(size_t) i];
        if (v > silenceDb + 1.0f) v += s.tilt * (float) std::log2 (logGrid.frequency (i) / 1000.0);
        top = std::max (top, v);
    }
    for (auto& f : t.fundamentals) f.db += s.tilt * (float) std::log2 (f.freq / 1000.0);

    const float shift = s.normalize && top > silenceDb + 1.0f ? -top : 0.0f;
    for (int i = 0; i < gridPoints; ++i)
    {
        t.curve[(size_t) i] = t.level[(size_t) i] + shift;
        if (s.peaks) t.peak[(size_t) i] = std::max (t.peak[(size_t) i], t.curve[(size_t) i]);
    }
    for (auto& f : t.fundamentals) f.db += shift;
}

} // namespace polyspectral
