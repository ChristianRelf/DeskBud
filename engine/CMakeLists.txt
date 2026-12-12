add_library(deskbud_engine STATIC
    core/Clock.h core/Error.h core/Math.h core/Random.h core/Log.h core/Log.cpp
    animation/Easing.h animation/Easing.cpp
    animation/Pose.h animation/Pose.cpp
    animation/AnimationClip.h animation/AnimationClip.cpp
    animation/AnimationMixer.h animation/AnimationMixer.cpp
    assets/JsonReader.h assets/JsonReader.cpp
    assets/ZipArchive.h assets/ZipArchive.cpp assets/Inflate.cpp
    assets/BudPackage.h assets/BudPackage.cpp
    assets/CharacterFiles.h assets/CharacterFiles.cpp
    assets/CharacterLoader.h assets/CharacterLoader.cpp
    assets/CharacterLibrary.h assets/CharacterLibrary.cpp
    behaviours/Personality.h behaviours/Personality.cpp
    behaviours/Mood.h behaviours/Mood.cpp
    behaviours/Brain.h behaviours/Brain.cpp
    entities/Rig.h entities/Rig.cpp
    entities/CharacterDefinition.h
    entities/Companion.h entities/Companion.cpp
    input/InteractionTracker.h input/InteractionTracker.cpp
    ipc/JsonChannel.h ipc/JsonChannel.cpp
    ipc/SingleInstance.h ipc/SingleInstance.cpp
    particles/ParticleSystem.h particles/ParticleSystem.cpp
    persistence/DataDirectory.h persistence/DataDirectory.cpp
    persistence/Settings.h persistence/Settings.cpp
    persistence/Database.h persistence/Database.cpp
    physics/DesktopSpace.h physics/DesktopSpace.cpp
    physics/BodySimulation.h physics/BodySimulation.cpp
    physics/SpringBones.h physics/SpringBones.cpp
    rendering/Mesh.h
    rendering/Tessellator.h rendering/Tessellator.cpp
    rendering/RigRenderer.h rendering/RigRenderer.cpp
)
target_include_directories(deskbud_engine PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(deskbud_engine PUBLIC Qt6::Core Qt6::Network Qt6::Sql PRIVATE deskbud_warnings)
