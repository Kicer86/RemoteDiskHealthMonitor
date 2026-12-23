
// Build time tool: renders an SVG file into a multi-resolution Windows icon,
// so there is no need to keep a binary .ico file in the repository.
//
// Usage: svg2ico <input.svg> <output.ico>

#include <cstdio>

#include <QBuffer>
#include <QCoreApplication>
#include <QDataStream>
#include <QFile>
#include <QImage>
#include <QList>
#include <QPainter>
#include <QSvgRenderer>


namespace
{
    constexpr int IconSizes[] = {16, 20, 24, 32, 40, 48, 64, 128, 256};
    constexpr int PngSize = 256;        // by convention only the biggest image is stored as PNG

    QImage render(QSvgRenderer& renderer, int size)
    {
        QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);

        QPainter painter(&image);
        painter.setRenderHint(QPainter::Antialiasing);
        renderer.render(&painter);
        painter.end();

        return image.convertToFormat(QImage::Format_ARGB32);
    }

    QByteArray toPng(const QImage& image)
    {
        QByteArray data;
        QBuffer buffer(&data);
        buffer.open(QIODevice::WriteOnly);
        image.save(&buffer, "PNG");

        return data;
    }

    // BITMAPINFOHEADER followed by bottom-up BGRA pixels and 1bpp transparency mask
    QByteArray toDib(const QImage& image)
    {
        const int size = image.width();
        const int maskStride = (size + 31) / 32 * 4;
        const quint32 dataSize = size * size * 4 + maskStride * size;

        QByteArray data;
        QDataStream stream(&data, QIODevice::WriteOnly);
        stream.setByteOrder(QDataStream::LittleEndian);

        stream << quint32(40) << qint32(size) << qint32(size * 2)       // height covers both: pixels and mask
               << quint16(1) << quint16(32) << quint32(0) << dataSize
               << qint32(0) << qint32(0) << quint32(0) << quint32(0);

        for (int y = size - 1; y >= 0; --y)
            for (int x = 0; x < size; ++x)
                stream << quint32(image.pixel(x, y));

        for (int y = size - 1; y >= 0; --y)
        {
            QByteArray mask(maskStride, '\0');

            for (int x = 0; x < size; ++x)
                if (qAlpha(image.pixel(x, y)) == 0)
                    mask[x / 8] = static_cast<char>(mask[x / 8] | (0x80 >> (x % 8)));

            stream.writeRawData(mask.constData(), maskStride);
        }

        return data;
    }

    QByteArray toIco(QSvgRenderer& renderer)
    {
        QList<QByteArray> images;
        for (const int size: IconSizes)
        {
            const QImage image = render(renderer, size);
            images.append(size == PngSize? toPng(image): toDib(image));
        }

        QByteArray data;
        QDataStream stream(&data, QIODevice::WriteOnly);
        stream.setByteOrder(QDataStream::LittleEndian);

        // ICONDIR
        stream << quint16(0) << quint16(1) << quint16(images.size());

        // ICONDIRENTRY for each image
        quint32 offset = 6 + 16 * images.size();
        for (qsizetype i = 0; i < images.size(); ++i)
        {
            const quint8 size = static_cast<quint8>(IconSizes[i] % 256);        // 0 means 256
            const quint32 bytes = images[i].size();

            stream << size << size << quint8(0) << quint8(0)
                   << quint16(1) << quint16(32) << bytes << offset;

            offset += bytes;
        }

        for (const QByteArray& image: images)
            stream.writeRawData(image.constData(), image.size());

        return data;
    }
}


int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();

    if (args.size() != 3)
    {
        std::fprintf(stderr, "Usage: svg2ico <input.svg> <output.ico>\n");
        return 1;
    }

    QSvgRenderer renderer(args[1]);
    if (!renderer.isValid())
    {
        std::fprintf(stderr, "svg2ico: cannot load %s\n", qPrintable(args[1]));
        return 1;
    }

    const QByteArray ico = toIco(renderer);

    QFile output(args[2]);
    if (!output.open(QIODevice::WriteOnly) || output.write(ico) != ico.size() || !output.flush())
    {
        std::fprintf(stderr, "svg2ico: cannot write %s\n", qPrintable(args[2]));
        return 1;
    }

    return 0;
}
