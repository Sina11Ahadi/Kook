import QtQuick

Item {
    id: root
    property string accKey: "natural"
    property color strokeColor: "#EAECEF"
    property bool showNatural: false

    implicitWidth: (accKey === "natural" && !showNatural) ? 0 : Math.max(8, Math.round(height * 0.62))
    implicitHeight: 28
    visible: accKey !== "natural" || showNatural

    onAccKeyChanged: canvas.requestPaint()
    onStrokeColorChanged: canvas.requestPaint()
    onShowNaturalChanged: canvas.requestPaint()

    Canvas {
        id: canvas
        anchors.fill: parent
        antialiasing: true
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            var ctx = getContext("2d");
            ctx.reset();
            var w = width;
            var h = height;
            if (w <= 1 || h <= 1) return;

            ctx.strokeStyle = root.strokeColor;
            ctx.fillStyle = root.strokeColor;
            ctx.lineWidth = Math.max(1.5, h * 0.085);
            ctx.lineCap = "round";
            ctx.lineJoin = "round";

            function drawFlat(cx) {
                ctx.beginPath();
                ctx.moveTo(cx, h * 0.10);
                ctx.lineTo(cx, h * 0.84);
                ctx.bezierCurveTo(cx + w * 0.56, h * 0.72, cx + w * 0.56, h * 0.44, cx, h * 0.53);
                ctx.stroke();
            }

            if (root.accKey === "flat") {
                drawFlat(w * 0.28);
            } else if (root.accKey === "double_flat") {
                drawFlat(w * 0.14);
                drawFlat(w * 0.50);
            } else if (root.accKey === "koron") {
                // Vaziri koron: tall vertical stem with crisp hollow right-pointing triangle pennant
                var sx = w * 0.26;
                ctx.beginPath();
                ctx.moveTo(sx, h * 0.08);
                ctx.lineTo(sx, h * 0.88);
                ctx.stroke();

                ctx.beginPath();
                ctx.moveTo(sx, h * 0.11);
                ctx.lineTo(w * 0.86, h * 0.26);
                ctx.lineTo(sx, h * 0.41);
                ctx.closePath();
                ctx.stroke();
            } else if (root.accKey === "natural") {
                ctx.beginPath();
                ctx.moveTo(w * 0.30, h * 0.14);
                ctx.lineTo(w * 0.30, h * 0.66);
                ctx.lineTo(w * 0.72, h * 0.56);
                ctx.moveTo(w * 0.72, h * 0.86);
                ctx.lineTo(w * 0.72, h * 0.34);
                ctx.lineTo(w * 0.30, h * 0.44);
                ctx.stroke();
            } else if (root.accKey === "sori") {
                // Vaziri sori: '>' chevron crossed by a vertical bar
                ctx.beginPath();
                ctx.moveTo(w * 0.18, h * 0.30);
                ctx.lineTo(w * 0.82, h * 0.50);
                ctx.lineTo(w * 0.18, h * 0.70);
                ctx.moveTo(w * 0.62, h * 0.16);
                ctx.lineTo(w * 0.62, h * 0.84);
                ctx.stroke();
            } else if (root.accKey === "sharp") {
                ctx.beginPath();
                ctx.moveTo(w * 0.33, h * 0.15);
                ctx.lineTo(w * 0.33, h * 0.85);
                ctx.moveTo(w * 0.67, h * 0.11);
                ctx.lineTo(w * 0.67, h * 0.81);
                ctx.moveTo(w * 0.15, h * 0.40);
                ctx.lineTo(w * 0.85, h * 0.31);
                ctx.moveTo(w * 0.15, h * 0.67);
                ctx.lineTo(w * 0.85, h * 0.58);
                ctx.stroke();
            } else if (root.accKey === "double_sharp") {
                ctx.beginPath();
                ctx.moveTo(w * 0.20, h * 0.30);
                ctx.lineTo(w * 0.80, h * 0.70);
                ctx.moveTo(w * 0.80, h * 0.30);
                ctx.lineTo(w * 0.20, h * 0.70);
                ctx.stroke();
            }
        }
    }
}
