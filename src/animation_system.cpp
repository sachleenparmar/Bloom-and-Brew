#include "animation_system.hpp"
#include "tiny_ecs_registry.hpp"

void AnimationSystem::step(float elapsed_ms, std::optional<Entity> only_entity){
    for(Entity entity: registry.animations.entities){
        if (only_entity && entity != *only_entity) continue;
        Animation &anim = registry.animations.get(entity);

        if(!anim.play || anim.segments.empty()){
            continue;
        }
        //gets chosen animation
        AnimationSegment &seg = anim.segments[anim.current_segment];

        anim.timer_ms += elapsed_ms;

        if (anim.timer_ms > seg.frame_duration_ms) {
            anim.timer_ms -= seg.frame_duration_ms;
            anim.frame_index++;
            if (anim.frame_index >= seg.frames.size())
            {
                if (seg.loop){
                anim.frame_index=0;
                }else{
                    anim.frame_index = (int)seg.frames.size() - 1;//stay at final frame
                    anim.play = false;
                }
            }
            anim.row = seg.frames[anim.frame_index];
        }   
    }
}