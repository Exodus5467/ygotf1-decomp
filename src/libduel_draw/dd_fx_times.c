// @range 0x0884BA1C-0x0884BDB0
// @rodata 0x08870850-0x08870B90
/* Timing tables of the card effects: frame where the effect starts, frame of the hit (start + 8)
   and duration, by effect id (dd_fx_flare: 247-281; dd_fx_hit_se: 204-376). -1 = no visual. */
#include "libduel_draw.h"
#include "region.h"

void dd_fx_hit_times(int id, int *delay, int *hit, int *len)
{
    *len = 24;
    switch (id) {
    case FXID(248):
        *delay = 112;
        break;
    case FXID(249):
        *delay = 89;
        break;
    case FXID(250):
        *delay = 185;
        break;
    case FXID(251):
        *delay = 186;
        break;
    case FXID(252):
        *delay = 197;
        break;
    case FXID(254):
        *delay = -1;
        *hit = 167;
        return;
    case FXID(255):
        *delay = 129;
        break;
    case FXID(256):
        *delay = 167;
        break;
    case FXID(257):
        *delay = 170;
        break;
    case FXID(258):
        *delay = 202;
        break;
    case FXID(259):
        *delay = 185;
        *hit = 190;
        return;
    case FXID(260):
        *delay = 152;
        break;
    case FXID(261):
        *delay = 318;
        break;
    case FXID(262):
        *delay = 340;
        break;
    case FXID(263):
        *delay = 182;
        break;
    case FXID(264):
        *delay = 181;
        break;
    case FXID(265):
        *delay = 127;
        break;
    case FXID(267):
        *delay = 165;
        break;
    case FXID(268):
        *delay = 162;
        break;
    case FXID(269):
        *delay = 137;
        break;
    case FXID(270):
        *delay = 165;
        break;
    case FXID(271):
        *delay = 208;
        break;
    case FXID(272):
        *delay = 207;
        break;
    case FXID(273):
        *delay = 167;
        break;
    case FXID(274):
        *delay = 162;
        break;
    case FXID(275):
        *delay = 174;
        break;
    case FXID(277):
        *delay = 177;
        break;
    case FXID(278):
        *delay = 152;
        break;
    case FXID(280):
        *delay = 222;
        break;
    case FXID(281):
        *delay = 141;
        break;
    case FXID(282):
        *delay = 141;
        break;
    default:
        *delay = 0;
        *hit = 0;
        *len = 0;
        return;
    }
    *hit = *delay + 8;
}

void dd_fx_hit2_times(int id, int *delay, int *hit, int *len)
{
    *len = 1;
    switch (id) {
    case FXID(205):
    case FXID(206):
    case FXID(208):
    case FXID(210):
    case FXID(213):
    case FXID(214):
    case FXID(215):
    case FXID(220):
    case FXID(221):
    case FXID(222):
    case FXID(224):
    case FXID(225):
    case FXID(226):
    case FXID(227):
    case FXID(230):
    case FXID(231):
    case FXID(234):
    case FXID(235):
    case FXID(237):
    case FXID(238):
    case FXID(243):
    case FXID(244):
    case FXID(245):
    case FXID(246):
        *delay = 7;
        break;
    case FXID(207):
    case FXID(212):
    case FXID(229):
    case FXID(232):
    case FXID(233):
    case FXID(236):
    case FXID(240):
    case FXID(241):
    case FXID(242):
    case FXID(247):
        *delay = 12;
        break;
    case FXID(209):
    case FXID(219):
        *delay = 10;
        break;
    case FXID(211):
    case FXID(216):
        *delay = -1;
        *hit = 10;
        return;
    case FXID(217):
    case FXID(228):
        *delay = 11;
        break;
    case FXID(218):
    case FXID(239):
        *delay = 2;
        break;
    case FXID(291):
    case FXID(297):
    case FXID(299):
    case FXID(308):
    case FXID(309):
    case FXID(312):
    case FXID(313):
    case FXID(321):
    case FXID(322):
    case FXID(331):
    case FXID(332):
    case FXID(334):
        *delay = 7;
        break;
    case FXID(292):
    case FXID(300):
    case FXID(301):
    case FXID(302):
    case FXID(306):
    case FXID(307):
    case FXID(311):
    case FXID(315):
    case FXID(316):
    case FXID(317):
    case FXID(318):
    case FXID(319):
    case FXID(320):
    case FXID(323):
    case FXID(324):
    case FXID(325):
    case FXID(326):
    case FXID(328):
    case FXID(330):
        *delay = 12;
        break;
    case FXID(293):
    case FXID(329):
        *delay = 23;
        break;
    case FXID(294):
        *delay = 17;
        break;
    case FXID(298):
    case FXID(303):
        *delay = -1;
        *hit = 14;
        return;
    case FXID(304):
        *delay = 11;
        break;
    case FXID(305):
        *delay = 8;
        break;
    case FXID(314):
        *delay = 6;
        break;
    case FXID(327):
        *delay = 37;
        break;
    case FXID(335):
    case FXID(345):
    case FXID(349):
    case FXID(354):
    case FXID(355):
    case FXID(356):
        *delay = 10;
        break;
    case FXID(336):
        *delay = 39;
        break;
    case FXID(337):
    case FXID(338):
    case FXID(352):
    case FXID(360):
    case FXID(361):
    case FXID(377):
        *delay = 7;
        break;
    case FXID(340):
    case FXID(350):
    case FXID(351):
    case FXID(359):
    case FXID(363):
    case FXID(364):
    case FXID(365):
    case FXID(366):
    case FXID(370):
    case FXID(371):
    case FXID(372):
    case FXID(373):
    case FXID(374):
    case FXID(375):
    case FXID(376):
        *delay = 12;
        break;
    case FXID(341):
        *delay = -1;
        *hit = 18;
        return;
    case FXID(342):
    case FXID(343):
    case FXID(344):
        *delay = 8;
        break;
    case FXID(346):
        *delay = -1;
        *hit = 5;
        return;
    case FXID(347):
    case FXID(362):
        *delay = 11;
        break;
    case FXID(348):
    case FXID(357):
        *delay = 9;
        break;
    case FXID(358):
        *delay = -1;
        *hit = 0;
        return;
    case FXID(367):
        *delay = 2;
        break;
    case FXID(368):
    case FXID(369):
        *delay = 4;
        break;
    default:
        *delay = 0;
        *hit = 0;
        *len = 0;
        return;
    }
    *hit = *delay + 8;
}
