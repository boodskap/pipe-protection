// Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include "../firmware/pipe_protection/pipe_math.h"

static int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); failures++; } } while (0)

// The circuit by Kirchhoff's law. All voltages in mV against the middle of the supply, where the pipe is.
static float counts(double pipeMv, double contactOhm, double testMv) {
  const double wire = (-pipeMv / contactOhm + testMv / 20e6) / (1 / contactOhm + 1 / 30e6 + 1 / 20e6);
  return static_cast<float>(wire / 3 / 0.0625);
}
static pipe::Look look(double pipeMv, double contactOhm) {
  const float h = counts(pipeMv, contactOhm, 1650), l = counts(pipeMv, contactOhm, -1650);
  return pipe::judge(h, l, h);
}

int main() {
  using namespace pipe;
  const uint32_t MIN = 60000;

  // The right value and contact, over the whole range and also through a dry electrode
  for (double mv = -4300; mv <= 1500; mv += 50) {
    for (double ohm : {20e3, 30e3, 100e3, 300e3, 480e3}) {
      const Look a = look(mv, ohm);
      CHECK(a.good && std::abs(a.mv - mv) <= 1 && std::fabs(a.contactOhm - ohm) < ohm * 0.02 + 500);
    }
  }
  // No reading: too dry, a broken wire, or beyond the range
  CHECK(!look(-900, 600e3).good && look(-900, 600e3).contactOhm > 550e3f);
  CHECK(!look(-900, 1e9).good && look(-900, 1e12).contactOhm < 0);
  CHECK(!look(-4600, 20e3).good && !look(4600, 20e3).good);
  CHECK(look(850, 20e3).good && look(850, 20e3).mv == 850);  // wires swapped: a plus sign
  CHECK(look(0, 20e3).good && look(0, 20e3).mv == 0);         // wires touching: unprotected, so it warns

  {  // A steady drift between the three means cancels out
    const Look a = judge(counts(-900, 50e3, 1650), counts(-920, 50e3, -1650), counts(-940, 50e3, 1650));
    CHECK(a.good && std::abs(a.mv + 920) <= 1 && std::fabs(a.contactOhm - 50e3) < 2000);
    // A jump makes the contact unclear, but never negative
    const Look b = judge(counts(-900, 20e3, 1650), counts(-960, 20e3, -1650), counts(-900, 20e3, 1650));
    CHECK(b.good && b.contactOhm == 0 && b.mv <= -920 && b.mv >= -940);
  }

  {  // Not protected, with the delay and the way back
    ProtectionWatch w;
    CHECK(!w.update(-850, -850, 0, 30 * MIN, 0));  // just protected
    CHECK(!w.update(-849, -850, 0, 30 * MIN, 1 * MIN));
    CHECK(!w.update(-700, -850, 0, 30 * MIN, 30 * MIN));
    CHECK(w.update(-700, -850, 0, 30 * MIN, 31 * MIN));
    CHECK(w.update(-859, -850, 0, 30 * MIN, 32 * MIN));
    CHECK(!w.update(-860, -850, 0, 30 * MIN, 33 * MIN));
    CHECK(!w.update(500, -850, 0, 30 * MIN, 34 * MIN));
    CHECK(!w.update(-900, -850, 0, 30 * MIN, 50 * MIN));  // a short change starts over
    CHECK(!w.update(500, -850, 0, 30 * MIN, 70 * MIN));
    CHECK(!w.update(-4000, -850, 0, 0, 71 * MIN));  // 0: no upper limit
  }
  {  // Too much protection
    ProtectionWatch w;
    CHECK(!w.update(-1200, -850, -1200, 0, 0));
    CHECK(w.update(-1201, -850, -1200, 0, 1));
    CHECK(w.update(-1195, -850, -1200, 0, 2));
    CHECK(!w.update(-1190, -850, -1200, 0, 3));
    CHECK(!w.update(-900, -850, -800, 0, 4));  // limits the wrong way round: only the first counts
    CHECK(w.update(-840, -850, -800, 0, 5));
  }
  {  // Limits close together can still end a warning
    ProtectionWatch w;
    CHECK(w.update(0, -850, -860, 0, 0));
    CHECK(!w.update(-855, -850, -860, 0, 1));
  }
  {  // A fault does not end a warning, but starts the delay over
    ProtectionWatch w;
    w.update(-500, -850, 0, 0, 0);
    w.unknown();
    CHECK(w.alarm() && !w.update(-900, -850, 0, 0, 1));
    ProtectionWatch d;
    d.update(-500, -850, 0, 10 * MIN, 0);
    d.unknown();
    CHECK(!d.update(-500, -850, 0, 10 * MIN, 11 * MIN) && d.update(-500, -850, 0, 10 * MIN, 21 * MIN));
  }
  {  // The delay also holds when the clock starts again at 0
    ProtectionWatch w;
    const uint32_t t = UINT32_MAX - MIN;
    CHECK(!w.update(0, -850, 0, 5 * MIN, t) && w.update(0, -850, 0, 5 * MIN, t + 5 * MIN));
  }
  {
    FaultWatch f;
    f.update(false), f.update(false);
    CHECK(!f.fault());
    f.update(false);
    CHECK(f.fault());
    f.update(true);
    CHECK(!f.fault());
  }

  if (failures == 0) std::printf("All pipe arithmetic checks passed\n");
  return failures ? 1 : 0;
}
