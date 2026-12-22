#pragma once

#include <QWidget>
#include <vector>
#include "../AeroCore/FlightEnvelope.h"

class FlightEnvelopeWidget : public QWidget {
    Q_OBJECT

public:
    explicit FlightEnvelopeWidget(QWidget *parent = nullptr);

    void setAircraftProfile(const AeroCore::AircraftProfile& profile);
    void setLoadFactor(double load_factor_g);
    void setShowTextbookOverlay(bool show);
    void setOperatingState(double altitude_ft, double cas_kts, double delta_isa_c = 0.0);
    void setOperatingState(double altitude_ft, const AeroCore::HighAltitudeAirspeedState& aero, double delta_isa_c = 0.0);

signals:
    void pointSelected(double altitude_ft, double cas_kts, double tas_kts);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    struct PlotBounds {
        QRectF plotRect;
        double maxAlt = 45000.0;
        double maxTas = 600.0;
        int altStep = 10000;
        int tasStep = 100;
    };

    AeroCore::AircraftProfile m_profile;
    double m_altitude_ft = 35000.0;
    double m_cas_kts = 280.0;
    double m_delta_isa_c = 0.0;
    double m_load_factor_g = AeroCore::FlightEnvelope::DEFAULT_LOAD_FACTOR_G;
    bool m_show_textbook_overlay = false;
    AeroCore::HighAltitudeAirspeedState m_aero_state;
    bool m_has_aero_state = false;

    bool m_dragging = false;
    bool m_has_drag_bounds = false;
    PlotBounds m_drag_bounds;

    mutable bool m_envelope_cache_valid = false;
    mutable double m_cached_max_alt = -1.0;
    mutable std::vector<AeroCore::EnvelopePoint> m_cached_envelope;

    QRectF computePlotRect() const;
    PlotBounds computePlotBounds(const AeroCore::AircraftOperatingState& opState) const;
    const std::vector<AeroCore::EnvelopePoint>& getEnvelopePoints(double max_alt) const;
    double altToY(double alt_ft, const QRectF& plotRect, double max_alt) const;
    double yToAlt(double y, const QRectF& plotRect, double max_alt) const;
    double tasToX(double tas_kts, const QRectF& plotRect, double max_tas) const;
    double xToTas(double x, const QRectF& plotRect, double max_tas) const;
};
