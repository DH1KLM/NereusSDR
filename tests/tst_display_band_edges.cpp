// no-port-check: NereusSDR-original display consumer regressions, GPLv3.
// Modification history (NereusSDR):
// 2026-10-12 J.J. Boyd (KG4VCF), AI-assisted via OpenAI Codex.
#include <QtTest>
#include <QImage>
#include <QPainter>
#include <algorithm>
#include <limits>
#include "core/AppSettings.h"
#include "core/SampleRateCatalog.h"
#include "gui/SpectrumWidget.h"
#include "models/Band.h"
#include "models/BandPlanManager.h"
using namespace NereusSDR;

class TestDisplayBandEdges : public QObject {
    Q_OBJECT
private slots:
    void init() { AppSettings::instance().clear(); }
    void cleanup() { AppSettings::instance().clear(); }

    void lookupUsesExistingUnionIdentityBoundaries() {
        QCOMPARE(hamBandEdgesHz(13'900'000, 14'400'000),
                 (QVector<double>{14'000'000, 14'350'000}));
        QCOMPARE(hamBandEdgesHz(6'900'000, 7'400'000),
                 (QVector<double>{7'000'000, 7'300'000}));
        QCOMPARE(hamBandEdgesHz(143'000'000, 149'000'000),
                 (QVector<double>{144'000'000, 148'000'000}));
        QVERIFY(hamBandEdgesHz(14'360'000, 14'400'000).isEmpty());
        QVERIFY(hamBandEdgesHz(5'000'000, 5'010'000).isEmpty()); // WWV is not a ham boundary
        QVERIFY(hamBandEdgesHz(std::numeric_limits<double>::quiet_NaN(), 14'400'000).isEmpty());
        QVERIFY(hamBandEdgesHz(14'400'000, 13'900'000).isEmpty());
    }

    void actualFrequencyGridDrawsBandEdgeWithItsSelectedColor() {
        BandPlanManager manager;
        manager.loadPlans();
        manager.setActivePlan(QStringLiteral("IARU Region 1"));
        SpectrumWidget pan;
        pan.setBandPlanManager(&manager);
        pan.setFrequencyRange(14'175'000, 500'000);
        pan.setGridColor(Qt::transparent);
        pan.setGridFineColor(Qt::transparent);
        pan.setHGridColor(Qt::transparent);
        const QColor chosen(0x9a, 0xe9, 0x45);
        pan.setBandEdgeColor(chosen);
        QImage image(400, 100, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::black);
        {
            QPainter painter(&image);
            pan.drawFrequencyGridForTest(painter, image.rect());
        }
        QCOMPARE(image.pixelColor(60, 50), chosen); // existing 20m low edge
        QCOMPARE(image.pixelColor(340, 50), chosen); // existing 20m high edge
        QCOMPARE(image.pixelColor(200, 50), QColor(Qt::black));
        const QColor next(0x12, 0x34, 0x56);
        pan.setBandEdgeColor(next);
        image.fill(Qt::black);
        {
            QPainter painter(&image);
            pan.drawFrequencyGridForTest(painter, image.rect());
        }
        QCOMPARE(image.pixelColor(60, 50), next);
        QCOMPARE(image.pixelColor(340, 50), next);
    }

    void boundariesAtBothViewportEndsRemainVisible() {
        BandPlanManager manager;
        manager.loadPlans();
        manager.setActivePlan(QStringLiteral("IARU Region 1"));
        SpectrumWidget pan;
        pan.setBandPlanManager(&manager);
        pan.setFrequencyRange(14'175'000, 350'000);
        pan.setGridColor(Qt::transparent);
        pan.setGridFineColor(Qt::transparent);
        pan.setHGridColor(Qt::transparent);
        const QColor chosen(0x9a, 0xe9, 0x45);
        pan.setBandEdgeColor(chosen);
        QImage image(400, 100, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::black);
        QPainter painter(&image);
        pan.drawFrequencyGridForTest(painter, image.rect());
        painter.end();
        QCOMPARE(image.pixelColor(0, 50), chosen);
        QCOMPARE(image.pixelColor(399, 50), chosen);
    }

    void noBoundaryIsInventedOutsideHamCoverage() {
        BandPlanManager manager;
        manager.loadPlans();
        manager.setActivePlan(QStringLiteral("IARU Region 1"));
        SpectrumWidget pan;
        pan.setBandPlanManager(&manager);
        pan.setFrequencyRange(5'000'000, 10'000);
        pan.setGridColor(Qt::transparent);
        pan.setGridFineColor(Qt::transparent);
        pan.setHGridColor(Qt::transparent);
        pan.setBandEdgeColor(QColor(Qt::red));
        QImage image(400, 100, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::black);
        QPainter painter(&image);
        pan.drawFrequencyGridForTest(painter, image.rect());
        painter.end();
        for (int x = 0; x < image.width(); ++x) {
            QCOMPARE(image.pixelColor(x, 50), QColor(Qt::black));
        }
    }

    void regionalPlanAndToggleControlThe80mEdge() {
        BandPlanManager manager;
        manager.loadPlans();
        manager.setActivePlan(QStringLiteral("IARU Region 1"));
        SpectrumWidget pan;
        pan.setBandPlanManager(&manager);
        pan.setFrequencyRange(3'750'000, 600'000);
        pan.setGridColor(Qt::transparent);
        pan.setGridFineColor(Qt::transparent);
        pan.setHGridColor(Qt::transparent);
        pan.setBandEdgeColor(Qt::red);
        QImage image(600, 100, QImage::Format_ARGB32_Premultiplied);
        const auto paint = [&] {
            image.fill(Qt::black);
            QPainter painter(&image);
            pan.drawFrequencyGridForTest(painter, image.rect());
        };
        paint();
        QCOMPARE(image.pixelColor(350, 50), QColor(Qt::red));
        QCOMPARE(image.pixelColor(550, 50), QColor(Qt::black));
        manager.setActivePlan(QStringLiteral("IARU Region 2"));
        paint();
        QCOMPARE(image.pixelColor(350, 50), QColor(Qt::black));
        QCOMPARE(image.pixelColor(550, 50), QColor(Qt::red));
        pan.setRegionalBandViewEnabled(false);
        paint();
        QCOMPARE(image.pixelColor(550, 50), QColor(Qt::black));
    }

    void bandViewKeepsTheCaptureRateAndVfo() {
        SpectrumWidget pan;
        pan.setSampleRate(384'000);
        pan.setFrequencyRange(3'670'800, 384'000);
        pan.setVfoFrequency(3'670'800);
        pan.showBandView(3'500'000, 3'800'000);
        QCOMPARE(pan.centerFrequency(), 3'650'000.0);
        QCOMPARE(pan.bandwidth(), 300'000.0);
        QCOMPARE(pan.sampleRate(), 384'000.0);
        QCOMPARE(pan.vfoFrequency(), 3'670'800.0);
        pan.setRegionalBandViewEnabled(false);
        pan.showBandView(3'600'000, 3'700'000);
        QCOMPARE(pan.bandwidth(), 300'000.0);
    }

    void bandViewGeometryAcrossBundledPlans() {
        BandPlanManager manager;
        manager.loadPlans();
        SpectrumWidget pan;
        int checked = 0;
        for (const auto& plan : manager.plans()) {
            manager.setActivePlan(plan.name);
            for (const auto& band : manager.bandEnvelopes()) {
                const auto width = qRound64(band.highHz - band.lowHz);
                QVERIFY(width > 0);
                const double center = (band.lowHz + band.highHz) / 2.0;
                pan.setVfoFrequency(center);
                for (const auto rates : {std::span<const int>(kP1RatesBase),
                                         std::span<const int>(kP2Rates)}) {
                    const auto covering = std::lower_bound(rates.begin(), rates.end(), width);
                    const int rate = covering == rates.end() ? rates.back() : *covering;
                    const double span = std::min<double>(width, rate);
                    pan.setSampleRate(rate);
                    pan.showBandView(center - span / 2.0, center + span / 2.0);
                    QCOMPARE(pan.bandwidth(), span);
                    QCOMPARE(pan.centerFrequency(), center);
                    QCOMPARE(pan.vfoFrequency(), center);
                    QCOMPARE(pan.sampleRate(), double(rate));
                    ++checked;
                }
            }
        }
        QVERIFY(checked > 100);
        qInfo() << checked << "band envelopes checked with the P1 and P2 rate ladders";
    }
};
QTEST_MAIN(TestDisplayBandEdges)
#include "tst_display_band_edges.moc"
