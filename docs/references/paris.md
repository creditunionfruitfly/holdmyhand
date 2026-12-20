# Paris in the last hour of daylight

## The place

This is an invented walk along the Seine. Keep the river on the runner's right and a row of shops under renovation on the left. The open water leaves a clear patch of sky for the iron tower over Her shoulder. The nearest cues are the worn setts, plane trees and iron lamps. Beyond them, repeat the colour of the roofs in the water.

The season is late summer. A low sun crosses the route. The tower is visible by daylight throughout the run. The bank and the views are composed for the camera. They do not reproduce a particular address or photograph.

## Scale and layout

| Element | Scale anchor | Source |
| --- | --- | --- |
| Promenade | More than 10 hectares along 7 km of pedestrian banks | [Ville de Paris, Parc Rives de Seine](https://www.paris.fr/pages/les-rives-de-seine-s-offrent-a-vous-21328) |
| River | Varies from 30 to 200 m in Paris | [Ville de Paris, Paris sous toutes ses longueurs](https://www.paris.fr/pages/paris-sous-toutes-ses-longueurs-7504) |
| Downstream crossing | The Pont d’Iéna was widened to 35 m | [Ville de Paris, Pont d’Iéna](https://www.paris.fr/pages/lifting-reussi-pour-les-cavaliers-du-pont-d-iena-27479) |
| Roof line | The historical street-width rule allowed 20 m along a 20 m or wider avenue | [Paris urban planning report, p. 29](https://cdn.paris.fr/paris/2020/02/26/426d5f879d02acc6f87f400eb818f792.pdf#page=29) |
| Cast iron | The single pedestrian lanterns at Concorde stand 4.77 m tall | [City lighting survey, p. 27](https://cdn.paris.fr/paris/2024/10/01/annexes-concorde-5-BBVZ.pdf#page=27) |
| Plane trees | The city lists an adult London plane 16 m tall with a 152 cm trunk circumference, inventory 264742 | [Paris Data, Les arbres](https://opendata.paris.fr/explore/dataset/les-arbres/table/) |
| Barge | Freycinet gauge, 38.5 m long and 5.05 m wide | [Voies navigables de France, Seine basin](https://www.vnf.fr/vnf/app/uploads/2019/07/VNF-plaquette-chiffres-cl%C3%A9s-2018-%C3%A9dition-2019.pdf#page=3) |
| Tower | Four piers within a 410 ft square, platforms at 187, 377 and 906 ft | [SETE, key figures](https://www.toureiffel.paris/en/the-monument/key-figures) |

## Materials and light

| Surface | Visual cue | Rendering choice |
| --- | --- | --- |
| Stone | Joints stay dark while high spots catch low light | Filter the normal and roughness maps through the mip chain. Keep a larger weathering pattern independent of the small repeats. |
| Windows | A broken reflection of cool sky, with warmer rooms behind | Recess panes behind the reveals. Change the blinds and awnings along the row. |
| Roofs | Folded grey zinc, slate and chimney stacks | Give the slope and dormers a readable silhouette. [French national inventory of zinc roofing](https://pcilab-new.huma-num.fr/fiche-d-inventaire/fiche/463-les-savoir-faire-du-couvreur-zingueur-parisien) |
| Balconies | Strong horizontal bands at the second and fifth storeys | Preserve continuous iron rails against pale stone. [Ville de Paris on Haussmann](https://paris-v4.paris.fr/pages/haussmann-l-homme-qui-a-transforme-paris-23091) |
| Sun and sky | Amber direct light and a blue upper hemisphere | Separate the disc before tracing the irradiance field. The [CC0 sky material](https://polyhaven.com/a/qwantani_sunset_puresky) supplies no buildings or street geometry. |
| Water | Long highlights break into small glints toward the camera | Perturb reflected directions with travelling waves. Filter the distant slopes. |

## Physics and behaviour

The renovation hoist and piano share a vertical line. Use the gravity from [the gait data](../../data/gait.json) after release. A rolling cask turns by distance divided by its outer radius. A suspended beam follows an arc about a fixed pivot. Stage cues precede the obstacle reaching the track. Validate against the moving geometry with the runner holding either hand.

The upright lands one stride before the crossing. At that distance the runner can see the keyboard under the folded music rack. The `upright-keys` test casts a ray at each natural and accidental in every instance. The early fallboard blocked the upper row. The rack now folds back against the case, leaving the keyboard clear. The instrument has an original four-lobed brass inlay.

## Out of bounds

The [tower operator distinguishes the daytime monument from its protected lighting](https://www.toureiffel.paris/en/business/use-image-of-eiffel-tower). No illumination, sparkle display, trademarks, figure studies or destruction of a landmark. No signs from real shops. The construction mishaps stay on our fictional promenade.
