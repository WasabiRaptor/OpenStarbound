# Custom Humanoid Animation Tutorial
This is a tutorial on how to get started with using custom animations for your species instead of the hardcoded humanoid animation system used by retail starbound. This takes a bit more effort to setup your species, but can lead to being able to do much much more than the retail system allows.

I would suggest becoming familiar with starbound's networked animator which is used by Monster, Objects, Weapons/Tools, and Vehicles. This feature makes the player/npc entities (humanoids) use the same sytem for configuring their own animations, albiet with a few extra requirements to ensure that the animation can support everything the humanoid entity needs to function. Using this feature provides the same `animation` lua table to player scripts, and it supports all the same functionality, though certain parts of the animation are better controlled by the engine rather than script.

What this guide will cover:
- How to make your species use the new animation system.
- The requisites your animation MUST have for the species to use it.
- The scripts included in opensb.pak that can automatically populate your config with those requisites.
- Some of the new animation config features OSB adds that are useful in this context.

What this guide will not cover:
- Animation configs.
- How to add a species to a game.
- Retail's humanoid config values.


## 1. Making a species use an animation config
To make a species use custom animations is rather simple. All species load data from a 'humanoid config' by default they load from one in the base game's assets at `/humanoid.config` one can make their species load their own config instead of the default by defining a path in your species file like so.
```json
{
	"humanoidConfig": "/path/to/config.config",
}
```
Now, whether you have defined a custom config, or choose to still inherit from the default one, a species file can also override inherited values with its own like so.
```json
{
	"humanoidOverrides": {}
}
```
In retail `"humanoidOverrides"` is used solely to override the boolean `"bodyFullbright": true` (which doesn't appear in `/humanoid.config` at all!) to make novakid glow. But it can be used to overrwrite ANY value appearing in the humanoid config.

With this explained, getting your species to use a custom animation is rather simple! After an animation is created, you can simply define the path at the `"animation"` value in your humanoid config. Using what was explained above this can be done two ways.
```json
{
	// in your humanoid config pointed to in your species file
	"animation": "/path/to/animation.animation",
}
```
```json
{
	// in the humanoid overrides of your species file
	"humanoidOverrides":{
		"animation" : "/path/to/animation.animation"
	}
}
Do note that there are certain requirements your animation must meet! Simply having an animation defined here will make the game attempt to use it, but if the animation doesn't meet the requirements necessary the game will likely crash when it tries to display the species!

OSB includes its own animation file and scripts that are used to imitate the hardcoded humanoid animations from retail, for a functional example, a species file would define this. The additional values here will be explained in the following steps.
```json
{
	"buildScripts" : "/humanoid/opensb/build.lua",
	"humanoidOverrides":{
		"useAnimation": true,
		"animation" : "/humanoid/opensb/humanoid.animation"
	}
}
```

## 2. Animation requirements
Please refer to [minimal.animation](https://github.com/OpenStarbound/OpenStarbound/blob/main/doc/tutorial/custom_humanoid_animation/minimal.animation) that should be in the same folder as this document, this config has the minimal requirements for a 'humanoid' to be able to use it. It will be explained in the broad sense, one may also want to refer to [humanoidConfig.md](https://github.com/OpenStarbound/OpenStarbound/blob/main/doc/json/openstarbound/humanoidConfig.md) for more technical detail on some things, as this tutorial will simply explain things in broad strokes.


### animatedParts.stateTypes
Firstly take a look at the animation `animatedParts.stateTypes`, and their priorities, states with higher priorties will take precedent to ones with lower priorities eg, `frontArmDance` has higher priority than `frontArm` so when a part has a `frontArmDance` state active it will take precedent over the partState of `frontArm`. All the stateTypes defined here are triggered by the engine directly, not by script, for things such as, when the arm is holding an item and rotating, whether that item is inside or outside the hand, and what 'dance' state that part is currently in. All of these states being active don't really care about time, you simply are in that state or you're not, doesn't matter how long, so it's best to leave them as single frame animations with an animation cyle of 0 that immediately ends.

Now you may be asking "wow thats a lot of animation states in the 'dance' states" and you are correct! It is a lot, the example here defines a state for every single frame for those parts in the vanilla humanoid `.frames` for that relevant part. This is because 'dances' for the hardcoded humanoids are what make them do specific animations like rubbing their hands by a fire and etc. These call for individual frames on each part and for arm rotations. Having a state for each frame that can be called by a dance lets us be able to make sure that part has a pose relevant to how that frame may have been used in retail, especially if say, our own frame for that animation might have been different in some way!


### animatedParts.parts
Secondly take a look at `animatedParts.parts` these are the actual moving parts of the animation, that use the stateTypes above to determine what state they are in. A part can have multiple partStates and the one of highest priority is the one that will be active. A part does not need to have any partStates though! And they all have base properties that are overwritten by the active state. 

Take note of the fact that for the arm parts, the transformation group for the relevant arm should only be set in that arm's rotation state! And for the item parts, take note of the `zLevel` property being ovewritten based on the state being inside or outside the hand.

You should also take note of the many part properties that are a coordinate pair point. These are used for a number of things, such as the rotation center for the arms and head. The other armor offsets are for the origin of particle effects armors give.

### transformationGroups
Because the humanoid entity has rotating parts, the animation must have transformation groups used for rotating parts of the body. Your animation doesn't neccessarily have to actively use all of these, but they must be defined or the game will throw errors when attempting to set the rotations.


### additional notes
Defining the 20 transform groups for the 20 cosmetic parts individually may not be neccessary due to some scripting explained in later steps. For if you are using [/humanoid/opensb/humanoid.animation](https://github.com/OpenStarbound/OpenStarbound/blob/main/assets/opensb/humanoid/opensb/humanoid.animation) as a reference, you may notice it does not define those groups within its own config.

The specific parts named and the coordinate pair on that part can be configured per species, they do not have to have the exact name and layout defined here, but a part with a point must exist for each of the points listed in [humanoidConfig.md](https://github.com/OpenStarbound/OpenStarbound/blob/main/doc/json/openstarbound/humanoidConfig.md)

This minimalist animation notably also, does not have *any* images in its animation part properties, as it is meant to be the bare minimum base to be expanded out from. For an actual example of how an animation might actually be used, do refer to [/humanoid/opensb/humanoid.animation](https://github.com/OpenStarbound/OpenStarbound/blob/main/assets/opensb/humanoid/opensb/humanoid.animation) but be aware this animation is missing a number of properties that are meant to be populated by its accompanying script [/humanoid/opensb/build.lua](https://github.com/OpenStarbound/OpenStarbound/blob/main/assets/opensb/humanoid/opensb/build.lua)


## 3. OpenSB Scripts

### postload
The first script to take note of is OSB's postload script. In postload, the script will scan the assets for any that are in the `/humanoid/` folder that end with `cosmetic.animation` Any such assets it finds it will create 20 duplicates with a number appended to the end `..cosmetic.animation.1`, `..cosmetic.animation.2` etc, meant to be used for the 20 cosemetic equipment slots. When creating those duplicates, it loads them as a raw string, and then does a number of string format replacements, meant for for controlling the layering and names of those parts to respect the 20 cosmetic slots.
Examples for the thing that would be captured and how they would be formatted below if they were slot 4
- `"zLevelSlot": 1.0` 					-> `"zLevel": 1.00004`
- `"flippedZLevelSlot": 1.0` 			-> `"flippedZLevel": 1.00004`
- `"zLevelChestLegsSlot": 1.0` 			-> `"zLevel": 1.00000`
- `"flippedZLevelChestLegsSlot": 1.0` 	-> `"flippedZLevel": 1.00000`
- `"zLevelSlot": -1.0` 					-> `"zLevel": -1.00016`
- `"flippedZLevelSlot": -1.0` 			-> `"flippedZLevel": -1.00016`
- `"zLevelChestLegsSlot": -1.0` 		-> `"zLevel": -1.00020`
- `"flippedZLevelChestLegsSlot": -1.0` 	-> `"flippedZLevel": -1.00020`
- `<slot>`								-> `4`
Note the ChestLegsSlot ones having a number that doesn't exactly line up with the slot number, this is because they occupy the same z space and can layer over eachother, so they have an array they index to determine their z order
`[14, 8, 2, 0, 15, 9, 3, 1, 4, 5, 6, 7, 10, 11, 12, 13, 16, 17, 18, 19]`

Take a look at the animations in [/humanoid/opensb/](https://github.com/OpenStarbound/OpenStarbound/blob/main/assets/opensb/humanoid/opensb/) for examples on how this is used.

### /humanoid/opensb/build.lua
OSB has a humanoid builder script that can automatically populate an animation with values from the values in the humanoid config that control retail's humanoid animations. [/humanoid/opensb/build.lua](https://github.com/OpenStarbound/OpenStarbound/blob/main/assets/opensb/humanoid/opensb/build.lua) The script recieves the `identity` of a humanoid, which is a table of the customization values. It also recieves `humanoidParameters` which is another table, containing values usually used to override the humanoid config, this is entity specific, and can be thought of similar to the instanced parameters of an item, `humanoidConfig` this is the `humanoidOverrides` value of your species merged with the file pointed to by the species `humanoidConfig` path, and optionally the final argument passed is the `npcHumanoidConfig` this is often going to be nil, and usually is only used by unique NPCs (like Koichi, Esther) and in the rare case it isn't nil, it should be used in place of the species's normal config, not merged with it.

The humanoid build script is run whenever a humanoid initializes, taking in those arguments, doing whatever logic it wants to modify the resulting humanoid config (which contains the animation) and then returns it. 

This particular build script is meant to read values from the humanoid config that are used by the retail SB animation system, and then use them to populate values in our more configurable animations.

A species file using it would probably have this.
```json
{
	"buildScripts" : "/humanoid/opensb/build.lua",
	"humanoidOverrides":{
		"useAnimation": true,
		"animation" : "/humanoid/opensb/humanoid.animation"
	}
}
```
The animation file used here does not have to be the one opensb provides, the script will populate values into the animation all the same.

Firstly, the script does guard against enabling the animation unless `useAnimation` in the humanoid config is true. This is primarily so the script could be loaded on all species and only use the animation system when it needs to, such as if a special cosmetic wants to use the animation system.

if `useBodyMask` or `useBodyHeadMask` are true, the script will also include `"/humanoid/opensb/bodyMask.animation"` or `"/humanoid/opensb/bodyHeadMask.animation"` respectively in the loaded animations. This maintains compatibility with the slightly expanded features OSB provides to the non-animator humanoids.

The script will also check for an array `cosmeticAnimations` in the humanoid config, if not it will fetch the array from `"/humanoid.config:cosmeticAnimations"` It will then iterate each entry in that array, for each one iterating from 1-20 and including the path given with the current index appended to the end. This is meant for fetching and including the 20 duplicated animations for the 20 cosmetic slots that were generated by postload.

All string identity values will then be set as the default tags in `globalTagDefaults` of the animation.

The `humanoidTiming` values of the humanoid config will then be read to overwrite the frames and cycles of the animation, as well as generate the `emoteAnimations` and `stateAnimations` tables in humanoid config which control what animations get triggered by the relevant humanoid state.

The `armWalkSeq` and `armRunSeq` arrays will be read and used to populate frame properties in the walk and run animations that set the `armSequenceFrame` animation tag.

If `animationMovementBobOffsets` isn't true, then the frame properties for the walk, run, and swim, body states will be populated with transformations for the `movementOffset` transformation group from the `walkBob`, `runBob`, and `swimBob` arrays.

If `animationHeadOffsets` isn't true, then several body animation states will have their properties populated with transformations for the `headOffset` transformation group from the `headRunOffset`, `headSwimOffset`, `headDuckOffset`, `headSitOffset`, and `headLayOffset` values in the humanoid config.

If `animationMovementOffsets` isn't true, then several body animation states will have their properties populated with transformations for the `movementOffset` transformation group from the `duckOffset`, `sitOffset`, `layOffset`, `jumpBob`, and `runFallOffset` values in the humanoid config.

If `bodyFullbright` is true, then the list of `bodyFullbrightParts` in the humanoid config will be used to set the relevant parts in the animation to fullbright.

Hand positions, armor offsets, and rotation centers are all populated into the relevant parts using the relevant values in the humanoid config.

`stateAnimationsBackwards` in humanoid config is then populated with walk and run animations set to play in reverse. Of particular note is the `runbackwards` state, which solely exists because back cosmetic items actually have unique frames when running backwards.

## 4. Relevant OSB animator features
Refer to [animation.md](https://github.com/OpenStarbound/OpenStarbound/blob/main/doc/json/openstarbound/animation.md)

The first main note is, animation states can recieve an argument to play in reverse by calling an animation with the fourth argument as true `animator.setAnimationState("stateType","state",false,true)`, this removes the need to create a unique state for an animation playing in reverse, unless it has unique frames. This fourth argument is most useful when defining the animation calls in `stateAnimationsBackwards`

The one of the most important things performance wise regarding the animator is the new `imageParts` property of animation parts. You can see examples of its use in the `cosmetic.animation` files in [/humanoid/opensb/](https://github.com/OpenStarbound/OpenStarbound/blob/main/assets/opensb/humanoid/opensb/) Why is this important for performance? because this makes it so instead of 20 different animation parts with 1 image, we have 1 animation part with 20 images, which is a HUGE difference. Individual animation parts contain a lot of processing for animation states and networking, which becomes quite intensive if you're adding 20 duplicates of the same part that are effectively doing the exact same processing unnecessarily, so its better to have a single part that simply has 20 images and does that processing once.

Another important thing is the transformGroup frame properties in stateTypes, because this ensures that part transformations are perfectly synced with the animation timing, and also reduces network load since it happens locally rather than the transformation having to be sent over the network when using lua scripts to transform transformation groups.
