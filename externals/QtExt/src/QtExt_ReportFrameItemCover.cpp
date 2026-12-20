#include "QtExt_ReportFrameItemCover.h"

#include <algorithm>
#include <cmath>

#include <QBuffer>
#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>

#include "QtExt_ReportStyle.h"
#include "QtExt_ReportUtilities.h"

namespace QtExt {

namespace {
	/*! Height of the band as a fraction of the sheet. */
	const double BAND_HEIGHT_FACTOR		= 0.36;
	/*! Height of the accent rule along the lower edge of the band in [mm]. */
	const double BAND_RULE_MM			= 1.0;
	/*! Height of the figure box in [mm] and the part of it that reaches up onto the band. */
	const double FIGURE_HEIGHT_MM		= 135;
	const double FIGURE_ON_BAND_MM		= 34;
	/*! Width of the figure box as a fraction of the printable width. */
	const double FIGURE_WIDTH_FACTOR	= 0.84;
	/*! Height of a row of the fact grid and of the result line in [mm]. */
	const double ROW_MM					= 11;
	/*! Columns of the fact grid. */
	const int FACT_COLUMNS				= 3;
	/*! Height of our logo on the band in [mm]. */
	const double VENDOR_LOGO_MM			= 7.0;
	/*! Font sizes in [mm], see mmFont(). */
	const double REPORT_TYPE_MM			= 3.0;
	const double TITLE_MM				= 10.5;
	const double SUBTITLE_MM			= 4.0;
	const double PROJECT_MM				= 6.0;
	const double VERDICT_MM				= 5.0;
	const double RESULT_TEXT_MM			= 3.6;
	const double FACT_LABEL_MM			= 2.5;
	const double FACT_VALUE_MM			= 3.4;
	/*! Points per millimetre, for the font sizes of the described cover. */
	const double PT_PER_MM				= 72.0/25.4;

	const QColor INK(0x2E, 0x3A, 0x46);
	const QColor MUTED(0x6B, 0x77, 0x80);
	const QColor RULE(0xD3, 0xDA, 0xDF);
	const QColor SUBTITLE_ON_BAND(0xC7, 0xD6, 0xDB);
	const QColor PASSED(0x1C, 0x7A, 0x5A);
	const QColor FAILED(0xB5, 0x40, 0x2B);
	const QColor PRELIMINARY(0xA8, 0x6A, 0x00);

	/*! \a base with a height of \a sizeMM millimetres on the device of \a painter, which draws in millimetres. */
	QFont mmFont(const QFont & base, double sizeMM, bool bold, const QPainter & painter) {
		QFont f(base);
		f.setPointSizeF(sizeMM * 72.0 / painter.device()->logicalDpiY());
		f.setBold(bold);
		return f;
	}

	/*! Draws \a text into \a rect, word-wrapped; returns the height it takes. */
	double wrappedText(QPainter & p, const QFont & font, const QColor & color, const QRectF & rect, const QString & text) {
		p.setFont(font);
		p.setPen(color);
		QRectF used;
		ReportStyle::drawText(p, rect, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, text, &used);
		return used.height();
	}

	/*! Draws \a text with its baseline at \a y, cut with an ellipsis to \a width. */
	void lineText(QPainter & p, const QFont & font, const QColor & color, double x, double y, double width,
				  const QString & text)
	{
		p.setFont(font);
		p.setPen(color);
		const QFontMetricsF fm(font, p.device());
		ReportStyle::drawText(p, QPointF(x, y), fm.elidedText(text, Qt::ElideRight, width));
	}

	/*! \a image with the white around its content made transparent: flood fill from the border over near-white
		pixels, so white inside the content stays. An image that is transparent already is returned as it is. */
	QImage clearBackground(const QImage & image) {
		QImage img = image.convertToFormat(QImage::Format_ARGB32);
		const int w = img.width(), h = img.height();
		if (w == 0 || h == 0 || qAlpha(img.pixel(0, 0)) < 255)
			return img;
		auto white = [&img](int x, int y) {
			const QRgb c = img.pixel(x, y);
			return qAlpha(c) == 255 && qRed(c) > 244 && qGreen(c) > 244 && qBlue(c) > 244;
		};
		std::vector<int> stack;
		std::vector<unsigned char> seen(w*h, 0);
		for (int x = 0; x < w; ++x) { stack.push_back(x); stack.push_back((h - 1)*w + x); }
		for (int y = 0; y < h; ++y) { stack.push_back(y*w); stack.push_back(y*w + w - 1); }
		while (!stack.empty()) {
			const int i = stack.back();
			stack.pop_back();
			if (seen[i])
				continue;
			seen[i] = 1;
			const int x = i % w, y = i / w;
			if (!white(x, y))
				continue;
			img.setPixel(x, y, qRgba(255, 255, 255, 0));
			if (x > 0) stack.push_back(i - 1);
			if (x + 1 < w) stack.push_back(i + 1);
			if (y > 0) stack.push_back(i - w);
			if (y + 1 < h) stack.push_back(i + w);
		}
		return img;
	}

	/*! Colour of the verdict of a check. */
	QColor verdictColor(TitlePageContent::ResultState state) {
		if (state == TitlePageContent::RS_Failed)
			return FAILED;
		if (state == TitlePageContent::RS_Preliminary)
			return PRELIMINARY;
		return PASSED;
	}

	/*! \a image encoded as PNG. */
	QByteArray toPng(const QImage & image) {
		QByteArray data;
		QBuffer buffer(&data);
		if (buffer.open(QIODevice::WriteOnly))
			image.save(&buffer, "PNG");
		return data;
	}

	/*! Scale of the customer logo on the band in [mm] per pixel: at most 40 mm wide and 13 mm high. */
	double logoScale(const QPixmap & logo) {
		return std::min(40.0/logo.width(), 13.0/logo.height());
	}

	/*! The customer logo on the white plate it stands on in the band, in the pixels of the logo. */
	QImage logoOnPlate(const QPixmap & logo) {
		const double s = logoScale(logo);
		const int padX = qRound(2.5/s);
		const int padY = qRound(2.0/s);
		QImage plate(logo.width() + 2*padX, logo.height() + 2*padY, QImage::Format_ARGB32_Premultiplied);
		plate.fill(Qt::transparent);
		QPainter p(&plate);
		p.setRenderHint(QPainter::Antialiasing, true);
		p.setRenderHint(QPainter::SmoothPixmapTransform, true);
		p.setPen(Qt::NoPen);
		p.setBrush(Qt::white);
		p.drawRoundedRect(QRectF(plate.rect()), 1.0/s, 1.0/s);
		p.drawPixmap(padX, padY, logo);
		return plate;
	}

	/*! \a pixmap scaled into \a box keeping its proportions, bottom centred. */
	QRectF fitted(const QSize & pixmap, const QRectF & box, bool bottom) {
		if (pixmap.isNull() || box.width() <= 0 || box.height() <= 0)
			return QRectF();
		const double s = std::min(box.width()/pixmap.width(), box.height()/pixmap.height());
		const double w = pixmap.width()*s, h = pixmap.height()*s;
		const double y = bottom ? box.bottom() - h : box.top() + 0.5*(box.height() - h);
		return QRectF(box.left() + 0.5*(box.width() - w), y, w, h);
	}
}


ReportFrameItemCover::ReportFrameItemCover(QPaintDevice * paintDevice, const TitlePageContent & content, double width,
										   double height, double scale, const QMarginsF & margins, const QFont & font) :
	ReportFrameItemBase(paintDevice, width, 0, 0, false),
	m_content(content),
	m_height(height),
	m_scale(scale),
	m_margins(margins),
	m_font(font)
{
	// the figure stands on the band: a white background would print as a white box on it
	if (m_content.m_figure != nullptr && !m_content.m_figure->isNull())
		m_figure = clearBackground(m_content.m_figure->toImage());
}


void ReportFrameItemCover::setCurrentRect() {
	m_currentRect = QRectF(0, 0, m_width, m_height);
}


void ReportFrameItemCover::drawItem(QPainter * painter, QPointF & pos) {
	if (m_scale <= 0)
		return;
	QPainter & p = *painter;
	// distance from the top of the printable area to this item: the header strip the first page leaves empty
	const double headerMM = pos.y()/m_scale;
	p.save();
	p.translate(pos);
	p.scale(m_scale, m_scale);
	p.setRenderHint(QPainter::Antialiasing, true);
	p.setRenderHint(QPainter::TextAntialiasing, true);
	p.setRenderHint(QPainter::SmoothPixmapTransform, true);

	// the printable area in millimetres, the margins the band bleeds into
	const double W = m_width/m_scale;
	const double H = m_height/m_scale;
	const double mL = m_margins.left()/m_scale, mT = m_margins.top()/m_scale;
	const double mR = m_margins.right()/m_scale, mB = m_margins.bottom()/m_scale;
	// the sheet above the item: page margin and the header strip
	const double above = mT + headerMM;
	const double sheetHeight = H + above + mB;

	const QColor band = ReportStyle::palette().m_primary;
	const QColor accent = ReportStyle::readableOn(ReportStyle::palette().m_accent, band, 3.0);
	const QColor onBand = ReportStyle::readableOn(QColor(Qt::white), band, 4.5);

	// *** band ***

	const double bandBottom = BAND_HEIGHT_FACTOR*sheetHeight - above;
	p.fillRect(QRectF(-mL, -above, W + mL + mR, bandBottom + above), band);
	p.fillRect(QRectF(-mL, bandBottom, W + mL + mR, BAND_RULE_MM), accent);

	// The planning office's logo on a white plate top left; ours in the same place only stands in for a missing
	// one, a cover that carries the customer logo shows that one alone.
	const bool hasCustomerLogo = m_content.m_logo != nullptr && !m_content.m_logo->isNull();
	const QPixmap & vendor = ReportStyle::vendorLogoOnBand();
	if (!hasCustomerLogo && !vendor.isNull() && vendor.height() > 0) {
		const double h = VENDOR_LOGO_MM;
		p.drawPixmap(QRectF(0, 3, h*vendor.width()/vendor.height(), h), vendor, QRectF(vendor.rect()));
	}
	if (hasCustomerLogo) {
		const QPixmap & logo = *m_content.m_logo;
		const double s = logoScale(logo);
		// the plate starts where our logo does, flush with the title below
		const QRectF logoRect(2.5, 3 + 2, logo.width()*s, logo.height()*s);
		p.setPen(Qt::NoPen);
		p.setBrush(Qt::white);
		p.drawRoundedRect(logoRect.adjusted(-2.5, -2, 2.5, 2), 1.0, 1.0);
		p.setBrush(Qt::NoBrush);
		p.drawPixmap(logoRect, logo, QRectF(logo.rect()));
	}

	// kind of report, title, subtitle
	double y = 26;
	if (!m_content.m_reportType.isEmpty()) {
		QFont eyebrow = mmFont(m_font, REPORT_TYPE_MM, false, p);
		eyebrow.setWeight(QFont::DemiBold);
		eyebrow.setLetterSpacing(QFont::PercentageSpacing, 108);
		eyebrow.setCapitalization(QFont::AllUppercase);
		lineText(p, eyebrow, accent, 0, y, W, m_content.m_reportType);
		y += 3;
	}
	y += wrappedText(p, mmFont(m_font, TITLE_MM, true, p), onBand, QRectF(0, y, W, 40), m_content.m_title);
	QStringList subtitles;
	for (const QString & line : m_content.m_subtitleLines)
		if (!line.trimmed().isEmpty())
			subtitles << line.trimmed();
	if (!subtitles.isEmpty())
		y += 1 + wrappedText(p, mmFont(m_font, SUBTITLE_MM, false, p), SUBTITLE_ON_BAND, QRectF(0, y + 1, W, 30),
							 subtitles.join("\n"));
	const double textBottom = y;

	// *** lower block, built from the foot of the page upwards ***

	const int factRows = ((int)m_content.m_facts.size() + FACT_COLUMNS - 1)/FACT_COLUMNS;
	const double gridTop = H - 2 - factRows*ROW_MM;
	const bool hasResult = m_content.m_resultState != TitlePageContent::RS_None;
	const double resultTop = hasResult ? gridTop - 3 - ROW_MM : gridTop;
	const double projectBaseline = resultTop - (hasResult ? 4 : 6);

	const double columnGap = 6;
	const double columnWidth = (W - (FACT_COLUMNS - 1)*columnGap)/FACT_COLUMNS;
	const QFont label = mmFont(m_font, FACT_LABEL_MM, false, p);
	const QFont value = mmFont(m_font, FACT_VALUE_MM, false, p);
	for (unsigned int i = 0; i < m_content.m_facts.size(); ++i) {
		const double x = (i % FACT_COLUMNS)*(columnWidth + columnGap);
		const double top = gridTop + (i / FACT_COLUMNS)*ROW_MM;
		p.setPen(QPen(RULE, 0.25));
		p.drawLine(QPointF(x, top), QPointF(x + columnWidth, top));
		lineText(p, label, MUTED, x, top + 4.2, columnWidth, m_content.m_facts[i].first);
		lineText(p, value, INK, x, top + 8.8, columnWidth, m_content.m_facts[i].second);
	}

	if (hasResult) {
		p.setPen(QPen(band, 0.4));
		p.drawLine(QPointF(0, resultTop), QPointF(W, resultTop));
		p.setPen(QPen(RULE, 0.25));
		p.drawLine(QPointF(0, resultTop + ROW_MM), QPointF(W, resultTop + ROW_MM));
		const QFont verdict = mmFont(m_font, VERDICT_MM, true, p);
		const double baseline = resultTop + 0.5*ROW_MM + 1.8;
		lineText(p, verdict, verdictColor(m_content.m_resultState), 0, baseline, W, m_content.m_resultVerdict);
		const double verdictWidth = QFontMetricsF(verdict, p.device()).horizontalAdvance(m_content.m_resultVerdict);
		lineText(p, mmFont(m_font, RESULT_TEXT_MM, false, p), INK, verdictWidth + 4, baseline, W - verdictWidth - 4,
				 m_content.m_resultText);
	}

	if (!m_content.m_project.isEmpty())
		lineText(p, mmFont(m_font, PROJECT_MM, true, p), band, 0, projectBaseline, W, m_content.m_project);

	// *** figure: on the lower edge of the band, clear of the text above and the block below ***

	if (!m_figure.isNull()) {
		const double boxTop = std::max(textBottom + 6, m_content.m_figureOnBand ? bandBottom - FIGURE_ON_BAND_MM
																				 : bandBottom + 8);
		const double boxBottom = std::min(boxTop + FIGURE_HEIGHT_MM, projectBaseline - 12);
		const double boxWidth = FIGURE_WIDTH_FACTOR*W;
		const QRectF box(0.5*(W - boxWidth), boxTop, boxWidth, boxBottom - boxTop);
		QRectF target = fitted(m_figure.size(), box, m_content.m_figureOnBand);
		// a wide figure (a chart rather than a building) stands across the edge of the band, not at the foot of
		// its box, where it would float in the middle of the page
		if (m_content.m_figureOnBand && m_figure.width() > 2*m_figure.height() && !target.isEmpty())
			target.moveTop(std::max(textBottom + 6, bandBottom - 0.4*target.height()));
		if (!target.isEmpty())
			p.drawImage(target, m_figure, QRectF(m_figure.rect()));
	}

	p.restore();
}


void ReportFrameItemCover::appendSemanticBlocks(std::vector<SemanticBlock> & blocks) const {
	// The image blocks are what an exporter without a cover of its own prints, see the header.
	const bool hasCustomerLogo = m_content.m_logo != nullptr && !m_content.m_logo->isNull();
	if (hasCustomerLogo) {
		SemanticBlock logo;
		logo.m_type = SemanticBlockType::Figure;
		logo.m_subType = QStringLiteral("ReportFrameItemCover");
		logo.m_imagePng = toPng(m_content.m_logo->toImage());
		logo.m_inCoverBand = true;
		blocks.push_back(logo);
	}

	// The title block as HTML in the colours of the white page, the subtitle and the facts as lines below
	// the title. The title and the subtitle lines may carry entities, the rest is plain text.
	const QColor primary = ReportStyle::palette().m_primary;
	const auto line = [&primary](const QString & text) {
		return htmlCaptionFormat(QString("<span style='color:%1;'>%2</span>").arg(primary.name(), text), FT_Header3);
	};
	QString html = QString("<h1 style='color:%1;'>%2</h1>").arg(primary.name(), m_content.m_title);
	if (!m_content.m_reportType.isEmpty())
		html += line(ReportStyle::escapeHtml(m_content.m_reportType));
	for (const QString & subtitle : m_content.m_subtitleLines)
		if (!subtitle.trimmed().isEmpty())
			html += line(subtitle.trimmed());
	if (!m_content.m_project.isEmpty())
		html += line(ReportStyle::escapeHtml(m_content.m_project));
	if (m_content.m_resultState != TitlePageContent::RS_None)
		html += line(ReportStyle::escapeHtml(m_content.m_resultVerdict + ": " + m_content.m_resultText));
	for (const std::pair<QString, QString> & fact : m_content.m_facts)
		html += line(ReportStyle::escapeHtml(fact.first + ": " + fact.second));

	SemanticBlock title;
	title.m_type = SemanticBlockType::Text;
	title.m_subType = QStringLiteral("ReportFrameItemCover");
	title.m_text = html;
	title.m_html = html;
	title.m_coverBand = coverDescription();
	blocks.push_back(title);

	if (!m_figure.isNull()) {
		SemanticBlock figure;
		figure.m_type = SemanticBlockType::Figure;
		figure.m_subType = QStringLiteral("ReportFrameItemCover");
		figure.m_imagePng = title.m_coverBand.m_figurePng;
		figure.m_inCoverBand = true;
		blocks.push_back(figure);
	}
}


SemanticCoverBand ReportFrameItemCover::coverDescription() const {
	SemanticCoverBand cover;
	if (m_scale <= 0)
		return cover;

	// the same geometry as drawItem(), without the header strip: the cover page of an export carries none
	const double W = m_width/m_scale;
	const double H = m_height/m_scale;
	const double mT = m_margins.top()/m_scale, mB = m_margins.bottom()/m_scale;
	const double bandBottom = BAND_HEIGHT_FACTOR*(H + mT + mB) - mT;

	const QColor band = ReportStyle::palette().m_primary;

	cover.m_color = band;
	cover.m_heightMM = bandBottom;
	cover.m_ruleColor = ReportStyle::readableOn(ReportStyle::palette().m_accent, band, 3.0);
	cover.m_ruleMM = BAND_RULE_MM;
	cover.m_paddingMM = 3;

	// the customer logo on its plate top left, our own in the same place only in its absence
	if (m_content.m_logo != nullptr && !m_content.m_logo->isNull()) {
		const QImage plate = logoOnPlate(*m_content.m_logo);
		cover.m_logoPng = toPng(plate);
		cover.m_logoWidthMM = plate.width()*logoScale(*m_content.m_logo);
	}
	else {
		const QPixmap & vendor = ReportStyle::vendorLogoOnBand();
		if (!vendor.isNull() && vendor.height() > 0) {
			cover.m_logoPng = toPng(vendor.toImage());
			cover.m_logoWidthMM = VENDOR_LOGO_MM*vendor.width()/vendor.height();
		}
	}

	cover.m_reportType = m_content.m_reportType;
	cover.m_reportTypeColor = cover.m_ruleColor;
	cover.m_reportTypePointSize = REPORT_TYPE_MM*PT_PER_MM;
	cover.m_title = m_content.m_title;
	cover.m_titleColor = ReportStyle::readableOn(QColor(Qt::white), band, 4.5);
	cover.m_titlePointSize = TITLE_MM*PT_PER_MM;
	for (const QString & line : m_content.m_subtitleLines)
		if (!line.trimmed().isEmpty())
			cover.m_subtitleLines << line.trimmed();
	cover.m_subtitleColor = SUBTITLE_ON_BAND;
	cover.m_subtitlePointSize = SUBTITLE_MM*PT_PER_MM;

	cover.m_textColor = INK;
	cover.m_mutedColor = MUTED;
	cover.m_project = m_content.m_project;
	cover.m_projectColor = band;
	cover.m_projectPointSize = PROJECT_MM*PT_PER_MM;
	if (m_content.m_resultState != TitlePageContent::RS_None) {
		cover.m_resultVerdict = m_content.m_resultVerdict;
		cover.m_resultText = m_content.m_resultText;
		cover.m_resultColor = verdictColor(m_content.m_resultState);
	}
	cover.m_resultPointSize = VERDICT_MM*PT_PER_MM;
	cover.m_resultTextPointSize = RESULT_TEXT_MM*PT_PER_MM;
	cover.m_facts = m_content.m_facts;
	cover.m_factColumns = FACT_COLUMNS;
	cover.m_factLabelPointSize = FACT_LABEL_MM*PT_PER_MM;
	cover.m_factValuePointSize = FACT_VALUE_MM*PT_PER_MM;

	// The figure cannot stand across the edge of the band in a document that reflows, so it gets the room
	// between the band and the block at the foot of the page, the same gaps as the printed cover.
	if (!m_figure.isNull()) {
		const int factRows = ((int)m_content.m_facts.size() + FACT_COLUMNS - 1)/FACT_COLUMNS;
		double footHeight = 2 + factRows*ROW_MM;
		if (m_content.m_resultState != TitlePageContent::RS_None)
			footHeight += 3 + ROW_MM;
		if (!m_content.m_project.isEmpty())
			footHeight += 12;
		const double boxHeight = std::min(FIGURE_HEIGHT_MM,
										  std::max(20.0, H - bandBottom - BAND_RULE_MM - 8 - footHeight - 12));
		const QRectF target = fitted(m_figure.size(), QRectF(0, 0, FIGURE_WIDTH_FACTOR*W, boxHeight), false);
		cover.m_figurePng = toPng(m_figure);
		cover.m_figureWidthMM = target.width();
		cover.m_figureHeightMM = target.height();
	}
	return cover;
}

} // namespace QtExt
