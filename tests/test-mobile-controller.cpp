// SPDX-License-Identifier: GPL-3.0-or-later
#include "../apple/shared/GalaxyPadControllerSlots.h"
#include "../apple/shared/GalaxyPadControllerInput.h"
#include "../apple/shared/GalaxyPadMenuInput.h"
#include "../apple/shared/GalaxyPadPointerTimeout.h"
#include <cassert>
#include <cstdio>
#include <limits>
int main() {
  GalaxyPadControllerSlots slots;
  auto initial=slots.Reconcile({0,11,11,22});
  assert(initial.assigned.size()==1 && slots.InstanceAt(0)==11);
  assert(slots.Reconcile({22,11}).assigned.empty()); // arrival ordering cannot steal P1
  auto handoff=slots.Reconcile({22});
  assert(handoff.removed.size()==1 && handoff.assigned.size()==1);
  assert(slots.InstanceAt(0)==22 && slots.SlotFor(11)==-1);
  assert(slots.Reconcile({}).removed.size()==1 && slots.InstanceAt(0)==0);

  using namespace galaxypad;
  PointerTimeout timeout;
  InputState cursor;
  cursor.pointerVisible=true;
  assert(timeout.visible(cursor,0,2,false));
  cursor.pointerX+=0.001f;
  assert(!timeout.visible(cursor,2,2,false)); // subthreshold gyro jitter
  cursor.pointerX+=0.01f;
  assert(timeout.visible(cursor,3,2,false));
  assert(timeout.visible(cursor,6,2,true)); // held aim
  cursor.buttons=A;
  assert(timeout.visible(cursor,10,2,false));
  cursor.buttons=0;
  cursor.pointerContact=true;
  InputMixer pointerMixer;
  pointerMixer.set(InputSource::Touch,cursor);
  assert(timeout.visible(pointerMixer.consume(),15,2,false));
  cursor.pointerContact=false;
  assert(!timeout.visible(cursor,18,2,false));
  assert(timeout.visible(cursor,20,0,false));
  assert(timeout.visible(cursor,25,2,false));
  cursor.pointerVisible=false;
  assert(!timeout.visible(cursor,26,2,false));
  MenuInput nav;
  using Step=MenuStep;
  auto move=[&](float x,float y,double t) {return nav.read(x,y,false,false,false,t);};
  assert(move(0,1,0)==Step::None);
  assert(move(0,0,0)==Step::None);
  assert(move(0,-1,0)==Step::Down && move(0,-1,.2)==Step::None && move(0,-1,.4)==Step::Down);
  assert(move(0,-.48,.45)==Step::None && move(0,.8,.5)==Step::Up);
  assert(move(0,0,.6)==Step::None && move(1,0,.7)==Step::Right);
  assert(move(1,0,2)==Step::None);
  move(0,0,3);
  assert(nav.read(0,0,true,false,false,4)==Step::Enter);
  assert(nav.read(0,0,true,false,false,5)==Step::None);
  move(0,0,6);
  assert(nav.read(0,0,false,true,false,7)==Step::Back);
  move(0,0,8);
  assert(nav.read(0,0,false,false,true,9)==Step::Close);
  OrbitRouter orbit;
  ControllerSnapshot stick;
  stick.rightX=1;
  assert(orbit.route(stick,true,false,false) && stick.rightX==0);
  stick.recenter=true;
  assert(!orbit.route(stick,true,false,false) && stick.recenter);
  assert(!orbit.route(stick,true,false,false) && !stick.recenter);
  assert(!orbit.route(stick,true,false,false));
  stick.recenter=true;
  assert(orbit.route(stick,true,false,false) && !stick.recenter);
  assert(!orbit.route(stick,true,true,false));
  assert(!orbit.route(stick,true,false,true));
  stick.leftShoulder=true; stick.rightY=0.75f;
  assert(!orbit.route(stick,true,false,false) && stick.rightY==0.75f);
  ControllerInput movement;
  movement.setMoveDeadZone(0.25f);
  movement.update({},0);
  stick={}; stick.moveX=0.2f;
  assert(movement.update(stick,0).moveX==0);
  stick.moveX=1;
  assert(movement.update(stick,0).moveX==1);
  ControllerMapping permutation;
  unsigned permutations=0;
  do {
    assert(permutation.valid() && permutation.apply(31)==(A|B|Spin|C|Z));
    for (unsigned game=0;game<5;++game) for (unsigned button=0;button<5;++button) {
      auto swapped=permutation.assigning(game,button);
      assert(swapped.valid() && swapped.physical[game]==button);
    }
    ++permutations;
  } while (std::next_permutation(permutation.physical.begin(),permutation.physical.end()));
  assert(permutations==120);
  ControllerMapping invalidMap; invalidMap.physical[0]=99;
  assert(!invalidMap.valid() && invalidMap.apply(1)==A);
  ControllerInput input;
  ControllerSnapshot pad;
  pad.a=true;
  assert(input.update(pad,1.f/60).buttons==0); // connected while held
  pad={}; input.update(pad,1.f/60);
  pad.a=pad.b=pad.x=pad.y=pad.leftTrigger=pad.menu=pad.options=true;
  auto held=input.update(pad,1.f/60);
  assert(held.buttons==(A|B|Spin|C|Z|Plus|Minus));
  input.reset();
  assert(input.update(pad,1.f/60).buttons==0);
  pad={}; input.update(pad,1.f/60);
  pad.rightX=1;
  auto aim=input.update(pad,1.f/60);
  assert(aim.pointerVisible && aim.pointerX>0.5f && aim.pointerY==0.5f);
  pad.rightShoulder=true;
  auto grab=input.update(pad,1.f/60);
  assert(grab.buttons==A && grab.pointerVisible && grab.pointerX>aim.pointerX);
  pad.rightTrigger=true;
  auto chord=input.update(pad,1.f/60);
  assert(chord.buttons==(A|B) && chord.pointerX>grab.pointerX);
  pad.rightShoulder=false;
  assert(input.update(pad,0).buttons==B); // release A without dropping B or aim
  pad.rightTrigger=false; pad.y=true;
  assert(input.update(pad,0).buttons==C); // camera remains reachable
  pad.y=false;
  aim=input.update(pad,0);
  pad.leftShoulder=true; pad.rightY=1;
  auto tilt=input.update(pad,1.f/60);
  assert(tilt.tiltX==1 && tilt.tiltY==1 && !tilt.pointerVisible);
  assert(tilt.pointerX==aim.pointerX);
  pad={};
  auto release=input.update(pad,1.f/60);
  assert(release.buttons==0 && release.tiltX==0 && release.tiltY==0);
  pad.recenter=true;
  auto centered=input.update(pad,1.f/60);
  assert(centered.pointerX==0.5f && centered.pointerY==0.5f);
  pad={}; pad.moveX=std::numeric_limits<float>::quiet_NaN(); pad.rightX=1;
  auto invalid=input.update(pad,std::numeric_limits<float>::infinity());
  assert(invalid.moveX==0 && invalid.pointerX==0.5f);
  auto bounded=input.update(pad,10);
  assert(bounded.pointerX<=0.563f);
  input.reset(); pad.moveX=1;
  assert(!input.update(pad,1.f/60).connected); // neutral gate covers axes too
  pad={}; input.update(pad,0);
  assert(input.update(pad,0).connected);
  input.setMapping(ControllerMapping{}.assigning(0,2));
  pad.a=true;
  assert(input.update(pad,0).buttons==0); // remapping requires release
  pad={}; input.update(pad,0);
  pad.a=true;
  assert(input.update(pad,0).buttons==Spin);
  puts("Galaxy controller ownership, mapping, pointer, tilt and reset tests pass");
}
