#include "NeedleRenderer.h"

#include <QMatrix4x4>
#include <QSGGeometryNode>
#include <QSGTransformNode>
#include <QSGVertexColorMaterial>
#include <QVector3D>
#include <QVector>
#include <algorithm>
#include <cmath>
#include <numbers>

// ============================================================================
// NeedleTicker
// ============================================================================

NeedleTicker::NeedleTicker(NeedleRenderer *owner)
    : QAbstractAnimation(owner)
    , m_owner(owner)
{
}

void NeedleTicker::updateCurrentTime(int currentTime)
{
    const double dt = (currentTime - m_last) / 1000.0;
    m_last = currentTime;
    if (dt > 0.0)
        m_owner->advance(std::min(dt, 1.0 / 20.0)); // フレーム落ち時も破綻させない
}

void NeedleTicker::updateState(State newState, State)
{
    if (newState == Running)
        m_last = currentTime();
}

// ============================================================================
// メッシュ生成ヘルパー
// ============================================================================

namespace {

struct Station {
    double y;      // 針の長手方向 (上が負)
    double halfW;  // 半幅
    double alpha;  // 0..1 (端のフェザー用)
};

void setVertex(QSGGeometry::ColoredPoint2D &v, double x, double y, const QColor &c, double alpha)
{
    const double a = std::clamp(c.alphaF() * alpha, 0.0, 1.0);
    // QSGVertexColorMaterial は乗算済みアルファを要求する
    v.set(float(x), float(y),
          uchar(std::lround(c.redF() * a * 255.0)),
          uchar(std::lround(c.greenF() * a * 255.0)),
          uchar(std::lround(c.blueF() * a * 255.0)),
          uchar(std::lround(a * 255.0)));
}

QColor shade(const QColor &c, double f)
{
    return QColor::fromRgbF(float(std::clamp(c.redF() * f, 0.0, 1.0)),
                            float(std::clamp(c.greenF() * f, 0.0, 1.0)),
                            float(std::clamp(c.blueF() * f, 0.0, 1.0)), c.alphaF());
}

// 断面5頂点 [外側フェザー, 左縁, 稜線, 右縁, 外側フェザー] のリボンを作る。
// 左右で明度を変え、稜線を明るくすることで立体的な針にする (光源は左上)。
void buildRibbon(QSGGeometry *g, const QVector<Station> &st, double feather,
                 const QColor &left, const QColor &ridge, const QColor &right)
{
    const int S = st.size();
    const int vCount = S * 5;
    const int iCount = (S - 1) * 4 * 6;
    g->allocate(vCount, iCount);
    auto *v = g->vertexDataAsColoredPoint2D();
    for (int s = 0; s < S; ++s) {
        const Station &k = st[s];
        const double w = k.halfW;
        setVertex(v[s * 5 + 0], -w - feather, k.y, left, 0.0);
        setVertex(v[s * 5 + 1], -w, k.y, left, k.alpha);
        setVertex(v[s * 5 + 2], 0.0, k.y, ridge, k.alpha);
        setVertex(v[s * 5 + 3], w, k.y, right, k.alpha);
        setVertex(v[s * 5 + 4], w + feather, k.y, right, 0.0);
    }
    quint16 *idx = g->indexDataAsUShort();
    int n = 0;
    for (int s = 0; s < S - 1; ++s) {
        for (int j = 0; j < 4; ++j) {
            const quint16 a = quint16(s * 5 + j);
            const quint16 b = quint16(s * 5 + j + 1);
            const quint16 c = quint16((s + 1) * 5 + j);
            const quint16 d = quint16((s + 1) * 5 + j + 1);
            idx[n++] = a; idx[n++] = b; idx[n++] = c;
            idx[n++] = b; idx[n++] = d; idx[n++] = c;
        }
    }
}

// ドーム状のセンターキャップ。簡易ライティングで頂点色を計算する。
void buildHub(QSGGeometry *g, double radius, double feather, const QColor &base)
{
    constexpr int N = 48; // 周方向分割
    constexpr int R = 7;  // 径方向分割
    const int vCount = 1 + R * N + N;
    const int iCount = N * 3 + (R - 1) * N * 6 + N * 6;
    g->allocate(vCount, iCount);
    auto *v = g->vertexDataAsColoredPoint2D();

    const QVector3D light = QVector3D(-0.45f, -0.65f, 0.62f).normalized(); // 画面座標 (y 下向き) で左上から
    const QVector3D halfVec = (light + QVector3D(0, 0, 1)).normalized();

    auto shadeAt = [&](double px, double py) {
        const double rho = std::min(1.0, std::hypot(px, py) / radius);
        const double nz = std::sqrt(std::max(0.05, 1.0 - rho * rho * 0.78));
        QVector3D n(float(px / radius * 0.88), float(py / radius * 0.88), float(nz));
        n.normalize();
        const double diff = std::max(0.0f, QVector3D::dotProduct(n, light));
        const double spec = std::pow(std::max(0.0f, QVector3D::dotProduct(n, halfVec)), 28.0) * 0.55;
        const double f = 0.32 + 0.85 * diff;
        QColor c = shade(base, f);
        return QColor::fromRgbF(float(std::min(1.0, c.redF() + spec)), float(std::min(1.0, c.greenF() + spec)),
                                float(std::min(1.0, c.blueF() + spec)), 1.0f);
    };

    setVertex(v[0], 0.0, 0.0, shadeAt(0.0, 0.0), 1.0);
    for (int k = 1; k <= R; ++k) {
        const double rho = radius * k / R;
        for (int i = 0; i < N; ++i) {
            const double a = 2.0 * std::numbers::pi * i / N;
            const double x = rho * std::cos(a);
            const double y = rho * std::sin(a);
            setVertex(v[1 + (k - 1) * N + i], x, y, shadeAt(x, y), 1.0);
        }
    }
    // フェザーリング
    for (int i = 0; i < N; ++i) {
        const double a = 2.0 * std::numbers::pi * i / N;
        const double rr = radius + feather;
        const double x = rr * std::cos(a);
        const double y = rr * std::sin(a);
        setVertex(v[1 + R * N + i], x, y, shadeAt(x * radius / rr, y * radius / rr), 0.0);
    }

    quint16 *idx = g->indexDataAsUShort();
    int n = 0;
    for (int i = 0; i < N; ++i) {
        idx[n++] = 0;
        idx[n++] = quint16(1 + i);
        idx[n++] = quint16(1 + (i + 1) % N);
    }
    for (int k = 1; k <= R; ++k) { // k == R はフェザーリングとの接続
        const int inner = 1 + (k - 1) * N;
        const int outer = 1 + k * N;
        for (int i = 0; i < N; ++i) {
            const int i2 = (i + 1) % N;
            idx[n++] = quint16(inner + i);  idx[n++] = quint16(outer + i);  idx[n++] = quint16(inner + i2);
            idx[n++] = quint16(inner + i2); idx[n++] = quint16(outer + i);  idx[n++] = quint16(outer + i2);
        }
    }
}

QSGGeometryNode *makeGeometryNode()
{
    auto *node = new QSGGeometryNode;
    auto *geom = new QSGGeometry(QSGGeometry::defaultAttributes_ColoredPoint2D(), 0, 0, QSGGeometry::UnsignedShortType);
    geom->setDrawingMode(QSGGeometry::DrawTriangles);
    node->setGeometry(geom);
    node->setMaterial(new QSGVertexColorMaterial);
    node->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    return node;
}

} // namespace

// ============================================================================
// NeedleRenderer
// ============================================================================

NeedleRenderer::NeedleRenderer(QQuickItem *parent)
    : QQuickItem(parent)
    , m_ticker(new NeedleTicker(this))
{
    setFlag(ItemHasContents, true);
    connect(this, &NeedleRenderer::appearanceChanged, this, [this] {
        m_geometryDirty = true;
        update();
    });
    connect(this, &NeedleRenderer::dynamicsChanged, this, &NeedleRenderer::kick);
}

void NeedleRenderer::setSpec(GaugeSpec *spec)
{
    if (m_spec == spec)
        return;
    if (m_specConnection)
        disconnect(m_specConnection);
    m_spec = spec;
    if (spec) {
        m_specConnection = connect(spec, &GaugeSpec::changed, this, &NeedleRenderer::kick);
        if (!m_initialized) {
            m_angle = spec->parkAngle(); // 電源投入時は休止位置から
            m_initialized = true;
        }
    }
    emit specChanged();
    kick();
}

void NeedleRenderer::setValue(double v)
{
    const bool same = (v == m_value) || (std::isnan(v) && std::isnan(m_value));
    if (same)
        return;
    m_value = v;
    emit valueChanged();
    kick();
}

void NeedleRenderer::setParked(bool p)
{
    if (m_parked == p)
        return;
    m_parked = p;
    emit parkedChanged();
    kick();
}

bool NeedleRenderer::moving() const
{
    return m_ticker->state() == QAbstractAnimation::Running;
}

double NeedleRenderer::targetAngle() const
{
    if (!m_spec)
        return 0.0;
    if (m_parked || !std::isfinite(m_value))
        return m_spec->parkAngle();
    return m_spec->angleFor(m_value);
}

void NeedleRenderer::kick()
{
    if (!m_spec)
        return;
    if (m_instant) {
        m_angle = targetAngle();
        m_velocity = 0.0;
        syncDisplay();
        update();
        return;
    }
    if (m_ticker->state() != QAbstractAnimation::Running) {
        m_ticker->start();
        emit movingChanged();
    }
}

void NeedleRenderer::advance(double dt)
{
    const double target = targetAngle();

    // 2次遅れ系 (ばね-ダンパー) を小刻みに積分。
    // 増加方向と減少方向で固有振動数を変え、実機のムーブメントらしい加減速にする。
    double remaining = dt;
    while (remaining > 0.0) {
        const double h = std::min(remaining, 0.004);
        remaining -= h;
        const double err = target - m_angle;
        const double omega = (err >= 0.0) == (m_spec && m_spec->sweepAngle() >= 0.0) ? m_riseOmega : m_fallOmega;
        const double acc = omega * omega * err - 2.0 * m_damping * omega * m_velocity;
        m_velocity = std::clamp(m_velocity + acc * h, -m_maxSpeed, m_maxSpeed);
        m_angle += m_velocity * h;
    }

    const double err = target - m_angle;
    if (std::abs(err) < 0.01 && std::abs(m_velocity) < 0.05) {
        m_angle = target;
        m_velocity = 0.0;
        m_ticker->stop(); // 静止したら再描画要求をやめる
        emit movingChanged();
    }
    syncDisplay();
    update();
}

void NeedleRenderer::syncDisplay()
{
    if (!m_spec)
        return;
    const double v = m_spec->valueForAngle(m_angle);
    if (v != m_displayValue) {
        m_displayValue = v;
        emit displayValueChanged();
    }
}

void NeedleRenderer::geometryChange(const QRectF &newGeometry, const QRectF &oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        m_geometryDirty = true;
        update();
    }
}

QSGNode *NeedleRenderer::updatePaintNode(QSGNode *oldNode, UpdatePaintNodeData *)
{
    const double r = std::min(width(), height()) / 2.0;
    if (!m_spec || r < 4.0) {
        delete oldNode;
        return nullptr;
    }

    QSGNode *root = oldNode;
    QSGTransformNode *shadowT = nullptr;
    QSGTransformNode *needleT = nullptr;
    QSGGeometryNode *shadowG = nullptr;
    QSGGeometryNode *needleG = nullptr;
    QSGTransformNode *hubT = nullptr;
    QSGGeometryNode *hubG = nullptr;

    if (!root) {
        root = new QSGNode;
        shadowT = new QSGTransformNode;
        needleT = new QSGTransformNode;
        hubT = new QSGTransformNode;
        shadowG = makeGeometryNode();
        needleG = makeGeometryNode();
        hubG = makeGeometryNode();
        shadowT->appendChildNode(shadowG);
        needleT->appendChildNode(needleG);
        hubT->appendChildNode(hubG);
        root->appendChildNode(shadowT);
        root->appendChildNode(needleT);
        root->appendChildNode(hubT);
        m_geometryDirty = true;
    } else {
        shadowT = static_cast<QSGTransformNode *>(root->childAtIndex(0));
        needleT = static_cast<QSGTransformNode *>(root->childAtIndex(1));
        hubT = static_cast<QSGTransformNode *>(root->childAtIndex(2));
        hubG = static_cast<QSGGeometryNode *>(hubT->firstChild());
        shadowG = static_cast<QSGGeometryNode *>(shadowT->firstChild());
        needleG = static_cast<QSGGeometryNode *>(needleT->firstChild());
    }

    if (m_geometryDirty) {
        m_geometryDirty = false;
        const double feather = 1.0;
        QVector<Station> st;
        if (m_style == Main && m_innerRatio > 0.0) {
            // 浮いた針: 根元 (inner) から先端まで。根元は丸めずにフェザーで消す
            const double len = r * m_lengthRatio;
            const double in = r * m_innerRatio;
            const double baseW = r * m_widthRatio * 0.5;
            const double tipW = r * m_tipWidthRatio * 0.5;
            st = {{-in + feather * 2.0, baseW * 0.6, 0.0},
                  {-in, baseW, 1.0},
                  {-len, tipW, 1.0},
                  {-len - feather * 1.5, tipW * 0.5, 0.0}};
        } else if (m_style == Main) {
            const double len = r * m_lengthRatio;
            const double tail = r * m_tailRatio;
            const double baseW = r * m_widthRatio * 0.5;
            const double tipW = r * m_tipWidthRatio * 0.5;
            st = {{tail + feather, baseW * 1.15, 0.0},
                  {tail, baseW * 1.15, 1.0},
                  {0.0, baseW, 1.0},
                  {-len, tipW, 1.0},
                  {-len - feather * 1.5, tipW * 0.5, 0.0}};
        } else {
            // ピークホールドマーカー: トラックの外側に置く細い刻み (針と見間違えない大きさ)
            const double outer = r * 0.955;
            const double inner = r * 0.885;
            const double w = r * 0.010;
            st = {{-outer - feather, w, 0.0},
                  {-outer, w, 1.0},
                  {-inner, w * 0.12, 1.0},
                  {-inner + feather * 1.5, 0.0, 0.0}};
            std::reverse(st.begin(), st.end());
        }

        buildRibbon(needleG->geometry(), st, feather, shade(m_color, 0.95), shade(m_color, 1.18), shade(m_color, 0.62));
        needleG->markDirty(QSGNode::DirtyGeometry);

        if (m_glowRatio > 0.0 && m_style == Main) {
            // 光: 針と同じ形を太らせ、大きなフェザーで周囲に滲ませる
            QVector<Station> gl = st;
            const double grow = r * m_glowRatio * 0.15;
            for (Station &k : gl)
                k.halfW += grow;
            QColor glow = m_color;
            glow.setAlphaF(0.16f);
            buildRibbon(shadowG->geometry(), gl, std::max(2.0, r * m_glowRatio), glow, glow, glow);
        } else if (m_shadowVisible && m_style == Main) {
            QVector<Station> sh = st;
            const QColor black(0, 0, 0, 120);
            buildRibbon(shadowG->geometry(), sh, std::max(2.0, r * 0.018), black, black, black);
        } else {
            shadowG->geometry()->allocate(0, 0);
        }
        shadowG->markDirty(QSGNode::DirtyGeometry);

        if (m_hubVisible && m_style == Main)
            buildHub(hubG->geometry(), r * m_hubRadiusRatio, feather, m_hubColor);
        else
            hubG->geometry()->allocate(0, 0);
        hubG->markDirty(QSGNode::DirtyGeometry);
    }

    // 回転は行列だけを更新 (ジオメトリは再生成しない)
    const QPointF c(width() / 2.0, height() / 2.0);
    QMatrix4x4 m;
    m.translate(float(c.x()), float(c.y()));
    m.rotate(float(m_angle), 0.0f, 0.0f, 1.0f);
    needleT->setMatrix(m);

    // 影は光源 (左上) と反対側の固定方向にずらす
    QMatrix4x4 ms;
    if (m_glowRatio > 0.0)
        ms.translate(float(c.x()), float(c.y())); // 光はずらさない
    else
        ms.translate(float(c.x() + r * 0.012), float(c.y() + r * 0.022));
    ms.rotate(float(m_angle), 0.0f, 0.0f, 1.0f);
    shadowT->setMatrix(ms);

    // センターキャップは回転させない (ライティングの向きを固定するため)
    QMatrix4x4 mh;
    mh.translate(float(c.x()), float(c.y()));
    hubT->setMatrix(mh);

    return root;
}
