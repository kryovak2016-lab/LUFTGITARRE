/* Where things are on the panel: written by tools/design/assets.py from the scene, do not edit */
#pragma once
namespace places {
struct At { float x, y; };
constexpr At KNOB[14] = { { 112.0f, 726.0f }, { 284.0f, 726.0f }, { 456.0f, 726.0f }, { 628.0f, 726.0f }, { 800.0f, 726.0f }, { 972.0f, 726.0f }, { 1144.0f, 726.0f }, { 112.0f, 878.0f }, { 284.0f, 878.0f }, { 456.0f, 878.0f }, { 628.0f, 878.0f }, { 800.0f, 878.0f }, { 972.0f, 878.0f }, { 1144.0f, 878.0f } };      /* the middle of the ring */
constexpr At CAP[14] = { { 105.4f, 720.5f }, { 279.2f, 720.5f }, { 453.0f, 720.5f }, { 626.7f, 720.5f }, { 800.5f, 720.5f }, { 974.3f, 720.5f }, { 1148.1f, 720.5f }, { 105.4f, 874.0f }, { 279.2f, 874.0f }, { 452.9f, 874.0f }, { 626.7f, 874.0f }, { 800.5f, 874.0f }, { 974.3f, 874.0f }, { 1148.1f, 874.0f } };       /* the middle of the cap's top */
constexpr At GKNOB[3] = { { 300.0f, 390.9f }, { 247.1f, 470.1f }, { 186.3f, 528.9f } }, GCAP[3] = { { 296.1f, 383.3f }, { 242.7f, 463.2f }, { 181.4f, 522.4f } };      /* on the guitar: the skirt, the cap */
constexpr At BLOCK[12] = { { 81.2f, 614.0f }, { 202.8f, 614.0f }, { 324.4f, 614.0f }, { 446.0f, 614.0f }, { 567.6f, 614.0f }, { 689.2f, 614.0f }, { 810.8f, 614.0f }, { 932.4f, 614.0f }, { 1054.0f, 614.0f }, { 1175.6f, 614.0f }, { 1297.2f, 614.0f }, { 1418.8f, 614.0f } }; constexpr At PICK[5] = { { 792.0f, 516.0f }, { 912.0f, 518.0f }, { 1031.0f, 515.0f }, { 1150.0f, 519.0f }, { 1269.0f, 516.0f } }; constexpr float STEP0 = 806.0f, STEPX = 21, STEPY = 446.0f;
}
