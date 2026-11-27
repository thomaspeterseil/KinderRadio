#ifndef dsp_full_loc
#define dsp_full_loc
#include <pgmspace.h>
/*************************************************************************************
    HOWTO:
    Copy this file to yoRadio/locale/displayL10n_custom.h
    and modify it
*************************************************************************************/
const char mon[] PROGMEM = "Mo";
const char tue[] PROGMEM = "Di";
const char wed[] PROGMEM = "Mi";
const char thu[] PROGMEM = "Do";
const char fri[] PROGMEM = "Fr";
const char sat[] PROGMEM = "Sa";
const char sun[] PROGMEM = "So";

const char monf[] PROGMEM = "Montag";
const char tuef[] PROGMEM = "Dienstag";
const char wedf[] PROGMEM = "Mittwoch";
const char thuf[] PROGMEM = "Donnerstag";
const char frif[] PROGMEM = "Freitag";
const char satf[] PROGMEM = "Samstag";
const char sunf[] PROGMEM = "Sonntag";

const char jan[] PROGMEM = "Jänner";
const char feb[] PROGMEM = "Februar";
const char mar[] PROGMEM = "März";
const char apr[] PROGMEM = "April";
const char may[] PROGMEM = "Mai";
const char jun[] PROGMEM = "Juni";
const char jul[] PROGMEM = "Juli";
const char aug[] PROGMEM = "August";
const char sep[] PROGMEM = "September";
const char octt[] PROGMEM = "Oktober";
const char nov[] PROGMEM = "November";
const char decc[] PROGMEM = "Dezember";

const char wn_N[]      PROGMEM = "NORTH";
const char wn_NNE[]    PROGMEM = "NNE";
const char wn_NE[]     PROGMEM = "NE";
const char wn_ENE[]    PROGMEM = "ENE";
const char wn_E[]      PROGMEM = "EAST";
const char wn_ESE[]    PROGMEM = "ESE";
const char wn_SE[]     PROGMEM = "SE";
const char wn_SSE[]    PROGMEM = "SSE";
const char wn_S[]      PROGMEM = "SOUTH";
const char wn_SSW[]    PROGMEM = "SSW";
const char wn_SW[]     PROGMEM = "SW";
const char wn_WSW[]    PROGMEM = "WSW";
const char wn_W[]      PROGMEM = "WEST";
const char wn_WNW[]    PROGMEM = "WNW";
const char wn_NW[]     PROGMEM = "NW";
const char wn_NNW[]    PROGMEM = "NNW";

const char* const dow[]     PROGMEM = { sun, mon, tue, wed, thu, fri, sat };
const char* const dowf[]    PROGMEM = { sunf, monf, tuef, wedf, thuf, frif, satf };
const char* const mnths[]   PROGMEM = { jan, feb, mar, apr, may, jun, jul, aug, sep, octt, nov, decc };
const char* const wind[]    PROGMEM = { wn_N, wn_NNE, wn_NE, wn_ENE, wn_E, wn_ESE, wn_SE, wn_SSE, wn_S, wn_SSW, wn_SW, wn_WSW, wn_W, wn_WNW, wn_NW, wn_NNW, wn_N };

const char    const_PlReady[]    PROGMEM = "[bereit]";
const char  const_PlStopped[]    PROGMEM = "[gestoppt]";
const char  const_PlConnect[]    PROGMEM = "[verbinden]";
const char  const_DlgVolume[]    PROGMEM = "LAUTSTÄRKE";
const char    const_DlgLost[]    PROGMEM = "KEIN WLAN";
const char  const_DlgUpdate[]    PROGMEM = "UPDATE";
const char const_DlgNextion[]    PROGMEM = "* NEXTION *";
const char const_getWeather[]    PROGMEM = "";
const char  const_waitForSD[]    PROGMEM = "SD EINLESEN";

const char        apNameTxt[]    PROGMEM = "WLAN NAME";
const char        apPassTxt[]    PROGMEM = "PASSWORT";
const char       bootstrFmt[]    PROGMEM = "Verbinde %s";
const char        apSettFmt[]    PROGMEM = "WLAN: http://%s/wlan";
#if EXT_WEATHER
const char       weatherFmt[]    PROGMEM = "%s, %.1f\011C \007 feels like: %.1f\011C \007 pressure: %d мм \007 humidity: %d%% \007 wind: %.1f m/s [%s]";
#else
const char       weatherFmt[]    PROGMEM = "%s, %.1f\011C \007 pressure: %d mm \007 humidity: %d%%";
#endif
const char     weatherUnits[]    PROGMEM = "metric";   /* standard, metric, imperial */
const char      weatherLang[]    PROGMEM = "de";       /* https://openweathermap.org/current#multi */

#endif
