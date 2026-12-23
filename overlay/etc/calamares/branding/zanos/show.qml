/* ZanOS slideshow for Calamares.
 *
 * Shows the ZanOS pictures from the brand folder while the installer copies
 * the system to the disk. Slides change every eight seconds.
 */
import QtQuick 2.0;
import calamares.slideshow 1.0;

Presentation
{
    id: presentation

    function nextSlide() {
        presentation.goToNextSlide();
    }

    Timer {
        interval: 8000
        running: presentation.activatedInCalamares
        repeat: true
        onTriggered: nextSlide()
    }

    Slide {
        Image {
            anchors.fill: parent
            source: "installer-slide-1.png"
            fillMode: Image.PreserveAspectCrop
        }
    }

    Slide {
        Image {
            anchors.fill: parent
            source: "installer-slide-2.png"
            fillMode: Image.PreserveAspectCrop
        }
    }

    Slide {
        Image {
            anchors.fill: parent
            source: "installer-slide-3.png"
            fillMode: Image.PreserveAspectCrop
        }
    }
}
