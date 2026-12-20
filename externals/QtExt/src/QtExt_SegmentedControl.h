/*	QtExt - Qt-based utility classes and functions (extends Qt library)

	Copyright (c) 2014-today, Institut für Bauklimatik, TU Dresden, Germany

	Primary authors:
	  Heiko Fechner    <heiko.fechner -[at]- tu-dresden.de>
	  Andreas Nicolai

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program.  If not, see <http://www.gnu.org/licenses/>.

	Dieses Programm ist Freie Software: Sie können es unter den Bedingungen
	der GNU General Public License, wie von der Free Software Foundation,
	Version 3 der Lizenz oder (nach Ihrer Wahl) jeder neueren
	veröffentlichten Version, weiter verteilen und/oder modifizieren.

	Dieses Programm wird in der Hoffnung bereitgestellt, dass es nützlich sein wird, jedoch
	OHNE JEDE GEWÄHR,; sogar ohne die implizite
	Gewähr der MARKTFÄHIGKEIT oder EIGNUNG FÜR EINEN BESTIMMTEN ZWECK.
	Siehe die GNU General Public License für weitere Einzelheiten.

	Sie sollten eine Kopie der GNU General Public License zusammen mit diesem
	Programm erhalten haben. Wenn nicht, siehe <https://www.gnu.org/licenses/>.
*/

#ifndef QtExt_SegmentedControlH
#define QtExt_SegmentedControlH

#include <QIcon>
#include <QSize>
#include <QString>
#include <QWidget>

#include <vector>

#include "QtExt_global.h"

class QButtonGroup;
class QPainter;
class QVariantAnimation;

namespace QtExt {

/*! A row of connected, mutually exclusive segments, of which exactly one is current.
	Replaces radio buttons or a combo box for a few short options that shall all stay visible.
	Drawn as a rounded track with a highlighted thumb behind the current segment, which slides over
	when the current segment changes. Colors follow the palette. Left/right arrow keys change the current segment.
*/
class QtExt_EXPORT SegmentedControl : public QWidget {
	Q_OBJECT
	Q_PROPERTY(int currentIndex READ currentIndex WRITE setCurrentIndex NOTIFY currentIndexChanged)
public:
	explicit SegmentedControl(QWidget * parent = nullptr);

	/*! Appends a segment and returns its index. The first segment becomes current without signal. */
	int addSegment(const QString & text, const QIcon & icon = QIcon());

	/*! Returns the number of segments. */
	int count() const;

	/*! Returns the index of the current segment, -1 if there are no segments. */
	int currentIndex() const;

	/*! Changes the text, needed for run-time switching of the language. */
	void setSegmentText(int index, const QString & text);

	/*! Changes the icon, for controls that are reused for different objects. */
	void setSegmentIcon(int index, const QIcon & icon);

	/*! Sets the tooltip of a segment. */
	void setSegmentToolTip(int index, const QString & toolTip);

	/*! Disabled segments cannot be picked by the user, the current segment remains unchanged. */
	void setSegmentEnabled(int index, bool enabled);

	/*! Hidden segments take no space, the current segment remains unchanged. */
	void setSegmentVisible(int index, bool visible);

	/*! Shows a thin progress bar at the bottom of a segment, e.g. a running calculation that the segment
		stands for. Values are clamped to 0..100; a negative value removes the bar (default). */
	void setSegmentProgress(int index, int percent);

	/*! Horizontal (default): segments side by side, icon beside the text. Vertical: segments stacked,
		icon above the text, e.g. as view switch in a vertical tool bar. The text is not wrapped automatically,
		longer segment texts need explicit line breaks ('\n'). */
	void setOrientation(Qt::Orientation orientation);
	/*! Returns the orientation, see setOrientation(). */
	Qt::Orientation orientation() const { return m_orientation; }

	/*! Size of the segment icons, the default is the small icon size of the style. */
	void setIconSize(const QSize & size);

public slots:
	/*! Makes a segment current, invalid indexes are ignored. */
	void setCurrentIndex(int index);

signals:
	/*! Emitted when the current segment changes, also when changed through setCurrentIndex(). */
	void currentIndexChanged(int index);

	/*! Emitted when the user clicks a segment (also the current one), after currentIndexChanged().
		Not emitted for setCurrentIndex(), so that requests of the user can be told apart from programmatic changes.
	*/
	void segmentClicked(int index);

protected:
	/*! Paints the track, the separators and the thumb, the segments paint their content on top. */
	void paintEvent(QPaintEvent *) override;

private:
	/*! Paints the raised thumb (a push button of the style, lighter than the track) into r. */
	void paintRaisedThumb(QPainter & painter, const QRect & r) const;

	/*! Returns the thumb rectangle, interpolated between previous and current segment while sliding. */
	QRectF thumbRect() const;

	/*! Holds the segments, the button id is the segment index. */
	QButtonGroup		*m_group = nullptr;
	/*! Moves the thumb from the previous to the current segment. */
	QVariantAnimation	*m_animation = nullptr;
	/*! Segment the thumb slides away from, -1 if not sliding. */
	int					m_previousIndex = -1;
	/*! See setOrientation(). */
	Qt::Orientation		m_orientation = Qt::Horizontal;
	/*! See setIconSize(), invalid: default of the segments. */
	QSize				m_iconSize;
};

} // namespace QtExt


#endif // QtExt_SegmentedControlH
