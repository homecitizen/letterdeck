#pragma once
#include <Arduino.h>
// Los posters integrados se generan con `py tools/make_posters.py` (no estan en el
// repositorio por derechos de autor). Si faltan, compila igual y muestra un marcador.
#if __has_include("embedded_posters.h") && __has_include("embedded_posters_extra.h")
#include "embedded_posters.h"
#include "embedded_posters_extra.h"
#else
#warning "Sin posters integrados: ejecuta  py tools/make_posters.py  para generarlos"
#include "posters_none.h"
#endif

enum MovieTheme {
    THEME_ALL_YEAR,
    THEME_HALLOWEEN,
    THEME_CHRISTMAS,
    THEME_OSCARS,
    THEME_ANNIVERSARY,
    THEME_LETTERBOXD_TOP,
    THEME_AUTEUR            // cine de autor (solo en la microSD)
};

enum AppLanguage {
    LANG_ES = 0,
    LANG_EN = 1
};

struct MovieItem {
    const char* title;
    int year;
    const char* director;
    const char* genre_es;
    const char* genre_en;
    float rating;              // Sobre 5.0 (estilo Letterboxd)
    MovieTheme theme;
    const char* tag_es;
    const char* tag_en;
    const char* quote_es;
    const char* quote_en;
    const char* curiosity_es;
    const char* curiosity_en;
    const char* synopsis_es;
    const char* synopsis_en;
    const char* posterUrl;
    const uint8_t* posterData; // Imagen JPEG integrada en Flash (108x162 px)
    size_t posterLen;

    const char* getGenre(AppLanguage lang) const { return (lang == LANG_EN) ? genre_en : genre_es; }
    const char* getTag(AppLanguage lang) const { return (lang == LANG_EN) ? tag_en : tag_es; }
    const char* getQuote(AppLanguage lang) const { return (lang == LANG_EN) ? quote_en : quote_es; }
    const char* getCuriosity(AppLanguage lang) const { return (lang == LANG_EN) ? curiosity_en : curiosity_es; }
    const char* getSynopsis(AppLanguage lang) const { return (lang == LANG_EN) ? synopsis_en : synopsis_es; }
};

// ═══════════════════════════════════════════════════════════════════════════
//  CATALOGO INTEGRADO BILINGÜE (ES/EN) CON POSTERS REALES INCORPORADOS
// ═══════════════════════════════════════════════════════════════════════════
static const MovieItem EMBEDDED_MOVIES[] = {
    // 1. The Shining (1980)
    {
        "The Shining", 1980, "Stanley Kubrick",
        "Terror Psicologico", "Psychological Horror",
        4.2f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"Aqui esta Johnny!\"", "\"Here is Johnny!\"",
        "Jack Nicholson improviso \"Here is Johnny!\". Kubrick rodo la toma de la puerta 60 veces con hachas reales.",
        "Jack Nicholson improvised \"Here is Johnny!\". Kubrick shot the door scene 60 times using real axes.",
        "Jack Torrance se traslada con su familia al aislado hotel Overlook para cuidar de el durante el invierno.",
        "Jack Torrance accepts a caretaker job at the isolated Overlook Hotel, where sinister forces affect him.",
        "https://image.tmdb.org/t/p/w185/uAR0AWqhQL1hQa69UDEbb2rE5Wx.jpg",
        poster_the_shining, poster_the_shining_len
    },
    // 2. Halloween (1978)
    {
        "Halloween", 1978, "John Carpenter",
        "Slasher", "Slasher Horror",
        3.7f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"La noche en que EL regreso a casa!\"", "\"The night HE came home!\"",
        "La mascara de Michael Myers era de William Shatner (Capitan Kirk) de 2 dolares pintada de blanco.",
        "Michael Myers mask was a 2 dollar William Shatner (Captain Kirk) mask spray-painted white.",
        "Quince anos despues de asesinar a su hermana, Michael Myers escapa de un hospital psiquiatrico.",
        "Fifteen years after murdering his sister, Michael Myers escapes from a mental asylum and returns.",
        "https://image.tmdb.org/t/p/w185/wijlZ3HaYMvlDTPqJoTCWKFkCPU.jpg",
        poster_halloween, poster_halloween_len
    },
    // 3. Scream (1996)
    {
        "Scream", 1996, "Wes Craven",
        "Terror / Meta", "Meta Horror / Slasher",
        4.0f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"Cual es tu pelicula de terror favorita?\"", "\"Whats your favorite scary movie?\"",
        "El doblador de Ghostface llamaba a los telefonos reales de los actores desde una furgoneta oculta.",
        "Ghostface voice actor Roger Jackson made real calls to actors on set from a hidden van outside.",
        "Un ano despues del asesinato de su madre, Sidney Prescott es acechada por un asesino con mascara.",
        "A year after her mothers death, Sidney Prescott is targeted by a masked killer obsessed with horror.",
        "https://image.tmdb.org/t/p/w185/lr9ZIrmuwVmZhpZuTCW8D9g0ZJe.jpg",
        poster_scream, poster_scream_len
    },
    // 4. Psycho (1960)
    {
        "Psycho", 1960, "Alfred Hitchcock",
        "Suspense", "Psychological Thriller",
        4.3f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"El mejor amigo de un muchacho es su madre.\"", "\"A boys best friend is his mother.\"",
        "Hitchcock uso sirope de chocolate en la ducha porque en blanco y negro lucia mas denso que la sangre.",
        "Hitchcock used chocolate syrup in the shower scene because it had better contrast in black and white.",
        "Una secretaria de Phoenix malversa fondos y se aloja en un recondito motel regentado por Norman Bates.",
        "A Phoenix secretary on the run checks into a remote motel run by a polite young man named Norman Bates.",
        "https://image.tmdb.org/t/p/w185/yz4QVqPx3h1hD1DfqqQkCq3rmxW.jpg",
        poster_psycho, poster_psycho_len
    },
    // 5. Alien (1979)
    {
        "Alien", 1979, "Ridley Scott",
        "Ciencia Ficcion", "Sci-Fi Horror",
        4.2f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"En el espacio nadie puede oir tus gritos.\"", "\"In space no one can hear you scream.\"",
        "La reaccion al reventapechos fue autentica: Ridley Scott no aviso al elenco de la explosion sangrienta.",
        "The crew reaction to the chestburster scene was real: Ridley Scott did not warn them about the blood.",
        "La tripulacion de la nave espacial Nostromo intercepta una senal de socorro desde un planeta desconocido.",
        "The crew of the commercial starship Nostromo investigates a distress call from an alien vessel.",
        "https://image.tmdb.org/t/p/w185/vfrQk5IPloGg1v9Rzbh2Eg3VGyM.jpg",
        poster_alien, poster_alien_len
    },
    // 6. The Thing (1982)
    {
        "The Thing", 1982, "John Carpenter",
        "Terror Sci-Fi", "Sci-Fi Horror",
        4.3f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"El hombre es el lugar mas calido donde esconderse.\"", "\"Man is the warmest place to hide.\"",
        "No hay ningun personaje femenino con dialogo; la unica voz de mujer es la del ordenador de ajedrez.",
        "There is no female character with dialogue; the only female voice is the chess computer.",
        "Un equipo de investigadores en la Antartida se enfrenta a un organismo alienigena que imita a sus victimas.",
        "A research team in Antarctica is hunted by a shape-shifting alien that assumes the appearance of victims.",
        "https://image.tmdb.org/t/p/w185/tzGY49kseSE9QAKk47uuDGwnSCu.jpg",
        poster_the_thing, poster_the_thing_len
    },
    // 7. The Silence of the Lambs (1991)
    {
        "The Silence of the Lambs", 1991, "Jonathan Demme",
        "Thriller", "Psychological Thriller",
        4.3f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"Uno del censo intento interrogarme. Me comi su higado con habas...\"", "\"A census taker tried to test me. I ate his liver with some fava beans...\"",
        "Anthony Hopkins solo sale 16 minutos en toda la pelicula, suficientes para ganar el Oscar a Mejor Actor.",
        "Anthony Hopkins appears on screen for only 16 minutes in the entire film, enough to win Best Actor.",
        "Una joven agente del FBI busca el consejo del encarcelado Dr. Hannibal Lecter para atrapar a un asesino.",
        "A young FBI trainee seeks the advice of imprisoned Dr. Hannibal Lecter to catch a serial killer.",
        "https://image.tmdb.org/t/p/w185/uS9m8OBk1A8eM9I042bx8XXpqAq.jpg",
        poster_the_silence_of_the_lambs, poster_the_silence_of_the_lambs_len
    },
    // 8. Hereditary (2018)
    {
        "Hereditary", 2018, "Ari Aster",
        "Terror Psicologico", "Psychological Horror",
        3.9f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"Hay cosas que se heredan... y no puedes escapar.\"", "\"Some things are in your blood... and you cant escape.\"",
        "Alex Wolff (Peter) se dio un golpe real contra el pupitre en clase, dislocandose la mandibula en la toma.",
        "Alex Wolff (Peter) actually slammed his face into the school desk on camera, dislocating his jaw.",
        "Tras la muerte de la matriarca, la familia Graham comienza a desentranar oscuros secretos sobre sus antepasados.",
        "After their reclusive grandmother dies, the Graham family discovers terrifying secrets about their ancestry.",
        "https://image.tmdb.org/t/p/w185/4GFPuL14eXi66V96xBWY73Y9PfR.jpg",
        poster_hereditary, poster_hereditary_len
    },
    // 9. Die Hard (1988)
    {
        "Die Hard", 1988, "John McTiernan",
        "Accion Navidena", "Holiday Action",
        4.1f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS SPECIAL",
        "\"Yippee-ki-yay, hijo de p***!\"", "\"Yippee-ki-yay, motherf***er!\"",
        "La sorpresa de Alan Rickman al caer es real: el equipo lo solto a la cuenta de 'dos' en vez de a 'tres'.",
        "Alan Rickmans shock while falling from Nakatomi was real: the stunt team dropped him on two not three.",
        "El oficial de policia John McClane intenta salvar a su esposa y rehenes en el rascacielos Nakatomi Plaza.",
        "NYPD officer John McClane takes on terrorists who seize an LA skyscraper during a Christmas party.",
        "https://image.tmdb.org/t/p/w185/7Bjd8kfmDSOzpmhySpEhkUyK2oH.jpg",
        poster_die_hard, poster_die_hard_len
    },
    // 10. Home Alone (1990)
    {
        "Home Alone", 1990, "Chris Columbus",
        "Comedia Familiar", "Holiday Comedy",
        3.9f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS SPECIAL",
        "\"Quedate con el cambio, sabandija asquerosa!\"", "\"Keep the change, ya filthy animal!\"",
        "La tarantula en la cara de Daniel Stern era autentica. Tuvo que fingir el grito sin emitir ruido.",
        "The tarantula on Daniel Sterns face was real. He had to mime his scream in dead silence.",
        "Un travieso nino de ocho anos es olvidado por error en casa durante las vacaciones familiares de Navidad.",
        "An eight-year-old troublemaker must protect his house from burglars when left home alone by mistake.",
        "https://image.tmdb.org/t/p/w185/onTSipZ8R3bliBdKfPtsDuHTdlL.jpg",
        poster_home_alone, poster_home_alone_len
    },
    // 11. The Nightmare Before Christmas (1993)
    {
        "The Nightmare Before Christmas", 1993, "Henry Selick",
        "Animacion Stop-Motion", "Stop-Motion Animation",
        4.0f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS SPECIAL",
        "\"Que es? Que es? Hay luces de color!\"", "\"Whats this? Whats this? Color everywhere!\"",
        "Requirio 100 personas durante 3 anos: rodar solo un minuto de film tomaba una semana de stop-motion.",
        "Took a crew of 100 people 3 full years: producing one minute of finished footage took an entire week.",
        "Jack Skellington, el rey de Ciudad de Halloween, descubre Ciudad de la Navidad y decide apoderarse de la fiesta.",
        "Jack Skellington, king of Halloween Town, discovers Christmas Town and tries to take over the holiday.",
        "https://image.tmdb.org/t/p/w185/oQffRNjK8e19rF7xVYEN8ew0j7b.jpg",
        poster_the_nightmare_before_christmas, poster_the_nightmare_before_christmas_len
    },
    // 12. It's a Wonderful Life (1946)
    {
        "It's a Wonderful Life", 1946, "Frank Capra",
        "Drama Fantastico", "Holiday Classic",
        4.5f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS SPECIAL",
        "\"Cada vez que suena una campana, un angel recibe sus alas.\"", "\"Every time a bell rings, an angel gets his wings.\"",
        "Invento la nieve de cine moderna mezclando agua, jabon y espuma de extintor para caminar sin ruido.",
        "Invented modern cinema snow by mixing water, soap, and foamite so actors could walk without loud noise.",
        "Un angel desciende a la Tierra para mostrarle a un desesperado empresario como habria sido el mundo sin el.",
        "An angel helps a frustrated businessman by showing what life would have been like without him.",
        "https://image.tmdb.org/t/p/w185/bSqt9rhDZx1Q7UZ86dBPKdNomp2.jpg",
        poster_its_a_wonderful_life, poster_its_a_wonderful_life_len
    },
    // 13. Pulp Fiction (1994)
    {
        "Pulp Fiction", 1994, "Quentin Tarantino",
        "Crimen / Culto", "Crime / Cult Classic",
        4.2f, THEME_ANNIVERSARY,
        "ANIVERSARIO (30 ANOS)", "ANNIVERSARY (30 YRS)",
        "\"Ezequiel 25:17. El camino del hombre justo...\"", "\"Ezekiel 25:17. The path of the righteous man...\"",
        "El coche descapotable de 1964 de Vincent Vega era del propio Tarantino y fue robado durante el rodaje.",
        "The 1964 Chevelle convertible driven by Vincent Vega belonged to Tarantino and was stolen on set.",
        "Las vidas de dos sicarios, la esposa de un ganster y un boxeador se entrelazan en historias de redencion.",
        "The lives of two mob hitmen, a boxer, a gangster and his wife intertwine in four tales of violence.",
        "https://image.tmdb.org/t/p/w185/vQWk5YBFWF4bZaofAbv0tShwBvQ.jpg",
        poster_pulp_fiction, poster_pulp_fiction_len
    },
    // 14. The Matrix (1999)
    {
        "The Matrix", 1999, "Lana & Lilly Wachowski",
        "Ciencia Ficcion", "Sci-Fi Action",
        4.2f, THEME_ANNIVERSARY,
        "ANIVERSARIO (25 ANOS)", "ANNIVERSARY (25 YRS)",
        "\"Toma la pastilla azul y despiertas. Toma la roja y te muestro el hoyo...\"", "\"You take the blue pill, the story ends. Take the red pill, you stay in Wonderland...\"",
        "La mitica lluvia de codigo verde digital son simbolos de recetas de sushi del libro de cocina del creador.",
        "The iconic digital rain is made of Japanese sushi recipes from the designers wife cookbook.",
        "Un hacker informatico descubre la verdadera naturaleza de su realidad y su papel en la guerra contra las maquinas.",
        "A computer hacker learns from mysterious rebels about the true nature of his reality and the machines.",
        "https://image.tmdb.org/t/p/w185/dXNAPwY7VrqMAo51EKhhCJfaGb5.jpg",
        poster_the_matrix, poster_the_matrix_len
    },
    // 15. Interstellar (2014)
    {
        "Interstellar", 2014, "Christopher Nolan",
        "Ciencia Ficcion", "Sci-Fi / Space",
        4.5f, THEME_ANNIVERSARY,
        "ANIVERSARIO (10 ANOS)", "ANNIVERSARY (10 YRS)",
        "\"El amor es lo unico capaz de trascender el tiempo y el espacio.\"", "\"Love is the one thing that transcends time and space.\"",
        "Para disenar el agujero negro Gargantua, crearon ecuaciones fisicas que generaron papers cientificos.",
        "To render the black hole Gargantua, Kip Thorne created new physics equations that yielded published papers.",
        "Un equipo de exploradores viaja a traves de un agujero de gusano en busca de un nuevo hogar para la humanidad.",
        "A team of explorers travels through a wormhole in space in an attempt to ensure humanity survival.",
        "https://image.tmdb.org/t/p/w185/yQvGrMoipbRoddT0ZR8tPoR7NfX.jpg",
        poster_interstellar, poster_interstellar_len
    },
    // 16. Parasite (2019)
    {
        "Parasite", 2019, "Bong Joon-ho",
        "Thriller / Drama", "Thriller / Drama",
        4.5f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"El plan que nunca falla es el que no tiene plan.\"", "\"You know what plan never fails? No plan at all.\"",
        "La imponente casa minimalista de la familia Park no existia: fue un decorado construido desde cero.",
        "The luxurious modernist Park family mansion did not exist: it was an open-air set built from scratch.",
        "La humilde familia Kim se infiltra meticulosamente en el opulento hogar de los acaudalados Park.",
        "Greed and class discrimination threaten the newly formed symbiotic relationship between families.",
        "https://image.tmdb.org/t/p/w185/7IiTTgloJzvGI1TAYymCfbfl3vT.jpg",
        poster_parasite, poster_parasite_len
    },
    // 17. Whiplash (2014)
    {
        "Whiplash", 2014, "Damien Chazelle",
        "Drama Musical", "Musical Drama",
        4.4f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"No hay palabras mas perjudiciales que 'buen trabajo'.\"", "\"There are no two words more harmful than 'good job'.\"",
        "La sangre en los platillos de la bateria era real: las manos de Miles Teller sangraron por el esfuerzo.",
        "The blood on the drum kit during rehearsals was authentic: Miles Teller played until his hands bled.",
        "Un prometedor joven baterista se inscribe en un conservatorio donde sus suenos son guiados por un despiadado instructor.",
        "A promising young drummer enrolls at a cut-throat music conservatory where his dreams are pushed hard.",
        "https://image.tmdb.org/t/p/w185/7fn624j5lj3xTme2SgiLCeuedmO.jpg",
        poster_whiplash, poster_whiplash_len
    },
    // 18. Blade Runner 2049 (2017)
    {
        "Blade Runner 2049", 2017, "Denis Villeneuve",
        "Ciencia Ficcion", "Neo-Noir / Sci-Fi",
        4.1f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"Todas las mejores memorias son de alguien mas.\"", "\"All the best memories are hers.\"",
        "Apenas se uso pantalla verde: Villeneuve exigio construir decorados gigantes y niebla practica real.",
        "Almost zero green screen was used: Villeneuve demanded massive real-scale sets and practical fog.",
        "El descubrimiento de un secreto oculto lleva al oficial K a localizar al antiguo blade runner Rick Deckard.",
        "Young Blade Runner K unearths a long-buried secret that leads him to track down former runner Rick Deckard.",
        "https://image.tmdb.org/t/p/w185/gajva2L0rPYkEWjzgFlBXCAVBE5.jpg",
        poster_blade_runner_2049, poster_blade_runner_2049_len
    },
    // 19. Fight Club (1999)
    {
        "Fight Club", 1999, "David Fincher",
        "Drama Psicologico", "Psychological Thriller",
        4.3f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"La primera regla del Club es: no hablas del Club de la Lucha.\"", "\"The first rule of Fight Club is: you do not talk about Fight Club.\"",
        "Brad Pitt y Edward Norton aprendieron a hacer jabon real y se rompieron piezas dentales para el film.",
        "Brad Pitt and Edward Norton took soapmaking classes and had a dentist chip their front teeth.",
        "Un oficinista insomne y un carismatico fabricante de jabon forman un club clandestino que se descontrola.",
        "An insomniac office worker and a devil-may-care soap maker form an underground fight club.",
        "https://image.tmdb.org/t/p/w185/jSziioSwPVrOy9Yow3XhWIBDjq1.jpg",
        poster_fight_club, poster_fight_club_len
    },
    // 20. The Godfather (1972)
    {
        "The Godfather", 1972, "Francis Ford Coppola",
        "Drama / Crimen", "Crime / Drama",
        4.5f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"Le voy a hacer una oferta que no podra rechazar.\"", "\"Im gonna make him an offer he cant refuse.\"",
        "El gato de Don Corleone era un callejero que Marlon Brando encontro en el set y metio en su regazo.",
        "The cat held by Don Corleone was a stray that Marlon Brando found on set and placed on his lap.",
        "El patriarca de una dinastia del crimen organizado transfiere el control de su imperio a su reacio hijo menor.",
        "The aging patriarch of an organized crime dynasty transfers control of his empire to his reluctant son.",
        "https://image.tmdb.org/t/p/w185/3bhkrj58Vtu7enYsRolD1fZdja1.jpg",
        poster_the_godfather, poster_the_godfather_len
    },
    // 21. The Exorcist (1973)
    {
        "The Exorcist", 1973, "William Friedkin",
        "Terror Sobrenatural", "Supernatural Horror",
        3.9f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"El poder de Cristo te obliga!\"", "\"The power of Christ compels you!\"",
        "El decorado del dormitorio se refrigeraba bajo cero para que el aliento de los actores se viera en pantalla.",
        "The bedroom set was refrigerated below freezing so the actors' breath would be visible on camera.",
        "Una madre busca la ayuda de dos sacerdotes cuando su hija de 12 anos es poseida por una entidad misteriosa.",
        "When a 12-year-old girl is possessed by a mysterious entity, her mother seeks the help of two priests.",
        "",
        poster_the_exorcist, poster_the_exorcist_len
    },
    // 22. Get Out (2017)
    {
        "Get Out", 2017, "Jordan Peele",
        "Terror / Thriller", "Horror / Thriller",
        4.1f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"Ahora estas en el lugar hundido.\"", "\"Now you're in the sunken place.\"",
        "Jordan Peele gano el Oscar al Mejor Guion Original: el primer guionista negro en lograrlo en esa categoria.",
        "Jordan Peele won the Oscar for Best Original Screenplay, the first Black screenwriter to win that category.",
        "Chris visita por fin a la familia de su novia blanca, pero la amabilidad excesiva esconde algo inquietante.",
        "Chris finally meets his white girlfriend's family, but their overly warm welcome hides something sinister.",
        "",
        poster_get_out, poster_get_out_len
    },
    // 23. Rosemary's Baby (1968)
    {
        "Rosemary's Baby", 1968, "Roman Polanski",
        "Terror Psicologico", "Psychological Horror",
        4.2f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"No es un sueno! Esta pasando de verdad!\"", "\"This is no dream! This is really happening!\"",
        "Ruth Gordon, la vecina entrometida Minnie Castevet, gano el Oscar a Mejor Actriz de Reparto por el papel.",
        "Ruth Gordon, the nosy neighbour Minnie Castevet, won the Oscar for Best Supporting Actress for the role.",
        "Una joven pareja se muda a un edificio de Nueva York y Rosemary empieza a sospechar de sus vecinos.",
        "A young couple moves into a New York building, and pregnant Rosemary begins to suspect her neighbours.",
        "",
        poster_rosemarys_baby, poster_rosemarys_baby_len
    },
    // 24. It Follows (2014)
    {
        "It Follows", 2014, "David Robert Mitchell",
        "Terror", "Horror",
        3.4f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"Es lento, pero no es tonto.\"", "\"It's slow, but it's not dumb.\"",
        "El director se inspiro en una pesadilla recurrente de su infancia en la que algo le seguia sin descanso.",
        "The director based it on a recurring childhood nightmare in which something slowly kept following him.",
        "Tras un encuentro intimo, Jay descubre que una presencia la persigue caminando y adopta cualquier rostro.",
        "After an intimate encounter, Jay is pursued by a walking presence that can take on anyone's face.",
        "",
        poster_it_follows, poster_it_follows_len
    },
    // 25. The Babadook (2014)
    {
        "The Babadook", 2014, "Jennifer Kent",
        "Terror Psicologico", "Psychological Horror",
        3.3f, THEME_HALLOWEEN,
        "HALLOWEEN PICK", "HALLOWEEN PICK",
        "\"Si esta en una palabra o en una mirada, no te libraras del Babadook.\"", "\"If it's in a word or it's in a look, you can't get rid of the Babadook.\"",
        "Parte del presupuesto artistico, incluido el libro desplegable del monstruo, se pago con un Kickstarter.",
        "Part of the art budget, including the monster's pop-up book, was raised through a Kickstarter campaign.",
        "Una madre viuda y su hijo descubren un inquietante libro infantil y una presencia empieza a acecharles.",
        "A widowed mother and her son find a disturbing children's book, and a sinister presence begins to haunt them.",
        "",
        poster_the_babadook, poster_the_babadook_len
    },
    // 26. Elf (2003)
    {
        "Elf", 2003, "Jon Favreau",
        "Comedia Navidena", "Christmas Comedy",
        3.5f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS PICK",
        "\"La mejor forma de contagiar la Navidad es cantar alto para que todos lo oigan.\"", "\"The best way to spread Christmas cheer is singing loud for all to hear.\"",
        "El famoso eructo de Buddy tras beberse el refresco lo doblo el actor de voz Maurice LaMarche.",
        "Buddy's famous burp after chugging the soda was dubbed by voice actor Maurice LaMarche.",
        "Un humano criado por los elfos de Santa Claus viaja a Nueva York para conocer a su padre biologico.",
        "A human raised by Santa's elves travels to New York City to find his biological father.",
        "",
        poster_elf, poster_elf_len
    },
    // 27. Gremlins (1984)
    {
        "Gremlins", 1984, "Joe Dante",
        "Comedia / Terror", "Horror Comedy",
        3.6f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS PICK",
        "\"No los mojes, apartalos de la luz y nunca les des de comer tras medianoche.\"", "\"Don't get them wet, keep them out of bright light, and never feed them after midnight.\"",
        "Su violencia, junto a la de Indiana Jones y el Templo Maldito, llevo a crear la calificacion PG-13.",
        "Its violence, along with Indiana Jones and the Temple of Doom, led to the creation of the PG-13 rating.",
        "Billy recibe por Navidad una adorable criatura, pero romper sus tres reglas desata el caos en el pueblo.",
        "Billy gets an adorable creature for Christmas, but breaking its three rules unleashes chaos on the town.",
        "",
        poster_gremlins, poster_gremlins_len
    },
    // 28. Love Actually (2003)
    {
        "Love Actually", 2003, "Richard Curtis",
        "Comedia Romantica", "Romantic Comedy",
        3.5f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS PICK",
        "\"Para mi, eres perfecta.\"", "\"To me, you are perfect.\"",
        "Christmas Is All Around, la cancion de Billy Mack, es una version del clasico Love Is All Around.",
        "Billy Mack's song Christmas Is All Around is a reworking of the classic Love Is All Around.",
        "Diez historias de amor entrelazadas en Londres durante las cinco semanas previas a la Navidad.",
        "Ten intertwined love stories unfold in London during the five weeks leading up to Christmas.",
        "",
        poster_love_actually, poster_love_actually_len
    },
    // 29. Klaus (2019)
    {
        "Klaus", 2019, "Sergio Pablos",
        "Animacion", "Animation",
        4.2f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS PICK",
        "\"Un acto desinteresado siempre provoca otro.\"", "\"A true selfless act always sparks another.\"",
        "Hecha en SPA Studios (Madrid) con animacion 2D e iluminacion pintada; gano el BAFTA y 7 premios Annie.",
        "Made at SPA Studios in Madrid with hand-drawn 2D and painted lighting; it won a BAFTA and 7 Annie Awards.",
        "Un cartero egoista destinado a una isla helada se alia con un juguetero solitario y cambia el pueblo.",
        "A selfish postman sent to a frozen island teams up with a reclusive toymaker and changes the town.",
        "",
        poster_klaus, poster_klaus_len
    },
    // 30. Edward Scissorhands (1990)
    {
        "Edward Scissorhands", 1990, "Tim Burton",
        "Fantasia / Romance", "Fantasy / Romance",
        3.9f, THEME_CHRISTMAS,
        "CINE NAVIDENO", "CHRISTMAS PICK",
        "\"No estoy terminado.\"", "\"I'm not finished.\"",
        "Fue uno de los ultimos papeles en cine de Vincent Price, idolo de Burton, que interpreta al Inventor.",
        "It was one of the last film roles of Vincent Price, Burton's idol, who plays the Inventor.",
        "Un joven artificial con tijeras en lugar de manos es acogido por una familia de un barrio residencial.",
        "An artificial young man with scissors for hands is taken in by a family in a pastel suburb.",
        "",
        poster_edward_scissorhands, poster_edward_scissorhands_len
    },
    // 31. Everything Everywhere All at Once (2022)
    {
        "Everything Everywhere All at Once", 2022, "Daniels",
        "Ciencia Ficcion / Comedia", "Sci-Fi / Comedy",
        4.2f, THEME_OSCARS,
        "TEMPORADA OSCAR", "OSCAR SEASON",
        "\"Por favor, se amable. Sobre todo cuando no sabemos que esta pasando.\"", "\"Please, be kind. Especially when we don't know what's going on.\"",
        "Gano 7 Oscar, incluida Mejor Pelicula; Michelle Yeoh fue la primera mujer asiatica en ganar Mejor Actriz.",
        "It won 7 Oscars including Best Picture; Michelle Yeoh became the first Asian woman to win Best Actress.",
        "Una agobiada duena de una lavanderia descubre que debe conectar con sus vidas en otros universos.",
        "A frazzled laundromat owner must connect with her lives in parallel universes to save the multiverse.",
        "",
        poster_everything_everywhere, poster_everything_everywhere_len
    },
    // 32. Oppenheimer (2023)
    {
        "Oppenheimer", 2023, "Christopher Nolan",
        "Drama Historico", "Historical Drama",
        4.2f, THEME_OSCARS,
        "TEMPORADA OSCAR", "OSCAR SEASON",
        "\"Ahora me he convertido en la Muerte, el destructor de mundos.\"", "\"Now I am become Death, the destroyer of worlds.\"",
        "La explosion de la prueba Trinity se recreo con efectos practicos, sin imagenes generadas por ordenador.",
        "The Trinity test explosion was recreated with practical effects, without computer-generated imagery.",
        "La historia del fisico J. Robert Oppenheimer y su papel en el desarrollo de la bomba atomica.",
        "The story of physicist J. Robert Oppenheimer and his role in the development of the atomic bomb.",
        "",
        poster_oppenheimer, poster_oppenheimer_len
    },
    // 33. Moonlight (2016)
    {
        "Moonlight", 2016, "Barry Jenkins",
        "Drama", "Drama",
        4.2f, THEME_OSCARS,
        "TEMPORADA OSCAR", "OSCAR SEASON",
        "\"En algun momento tienes que decidir por ti mismo quien vas a ser.\"", "\"At some point you gotta decide for yourself who you're gonna be.\"",
        "Gano el Oscar a Mejor Pelicula en 2017 tras anunciarse por error La La Land como ganadora.",
        "It won Best Picture in 2017 after La La Land was mistakenly announced as the winner.",
        "Tres etapas en la vida de Chiron, un joven negro que crece en un barrio dificil de Miami.",
        "Three chapters in the life of Chiron, a young Black man growing up in a rough Miami neighbourhood.",
        "",
        poster_moonlight, poster_moonlight_len
    },
    // 34. Pan's Labyrinth (2006)
    {
        "Pan's Labyrinth", 2006, "Guillermo del Toro",
        "Fantasia Oscura", "Dark Fantasy",
        4.2f, THEME_OSCARS,
        "TEMPORADA OSCAR", "OSCAR SEASON",
        "\"Y dicen que la princesa regreso al reino de su padre.\"", "\"And it is said that the princess returned to her father's kingdom.\"",
        "Doug Jones interpreta al Fauno y al Hombre Palido y aprendio sus frases en espanol sin hablar el idioma.",
        "Doug Jones plays both the Faun and the Pale Man and learned his lines in Spanish without speaking it.",
        "En la Espana de 1944, la nina Ofelia escapa de su cruel padrastro a un mundo de fantasia inquietante.",
        "In 1944 Spain, young Ofelia escapes her brutal stepfather into an eerie, captivating fantasy world.",
        "",
        poster_pans_labyrinth, poster_pans_labyrinth_len
    },
    // 35. Casablanca (1942)
    {
        "Casablanca", 1942, "Michael Curtiz",
        "Drama Romantico", "Romantic Drama",
        4.3f, THEME_OSCARS,
        "TEMPORADA OSCAR", "OSCAR SEASON",
        "\"Siempre nos quedara Paris.\"", "\"We'll always have Paris.\"",
        "El guion se reescribia durante el rodaje y los actores no supieron el final hasta casi el ultimo momento.",
        "The script was rewritten during filming and the cast did not know the ending until very late.",
        "Rick, dueno de un club en Casablanca, reencuentra a su antiguo amor, que necesita su ayuda para huir.",
        "Rick, a nightclub owner in Casablanca, meets his old flame again, who needs his help to escape.",
        "",
        poster_casablanca, poster_casablanca_len
    },
    // 36. Spirited Away (2001)
    {
        "Spirited Away", 2001, "Hayao Miyazaki",
        "Animacion / Fantasia", "Animation / Fantasy",
        4.4f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"Una vez conoces a alguien, nunca lo olvidas del todo.\"", "\"Once you've met someone you never really forget them.\"",
        "Fue la pelicula mas taquillera de Japon durante casi 20 anos y gano el Oscar de Animacion en 2003.",
        "It was Japan's highest-grossing film for almost 20 years and won the Animated Feature Oscar in 2003.",
        "Chihiro queda atrapada en un mundo de espiritus y debe trabajar en una casa de banos para salvar a sus padres.",
        "Chihiro is trapped in a spirit world and must work in a bathhouse to free her parents.",
        "",
        poster_spirited_away, poster_spirited_away_len
    },
    // 37. Goodfellas (1990)
    {
        "Goodfellas", 1990, "Martin Scorsese",
        "Crimen / Drama", "Crime / Drama",
        4.5f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"Desde que tengo uso de razon, siempre quise ser un gangster.\"", "\"As far back as I can remember, I always wanted to be a gangster.\"",
        "La escena de \"Gracioso como?\" se baso en algo que le paso de verdad a Joe Pesci, que la improviso.",
        "The \"Funny how?\" scene was based on a real experience of Joe Pesci, who improvised it in rehearsal.",
        "La vida de Henry Hill dentro de la mafia de Nueva York durante tres decadas, de la gloria a la caida.",
        "The story of Henry Hill and his life in the New York mob over three decades, from glory to downfall.",
        "",
        poster_goodfellas, poster_goodfellas_len
    },
    // 38. Back to the Future (1985)
    {
        "Back to the Future", 1985, "Robert Zemeckis",
        "Ciencia Ficcion / Aventura", "Sci-Fi / Adventure",
        4.2f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"Carreteras? A donde vamos no necesitamos carreteras.\"", "\"Roads? Where we're going, we don't need roads.\"",
        "Eric Stoltz rodo varias semanas como Marty McFly antes de ser sustituido por Michael J. Fox.",
        "Eric Stoltz filmed for several weeks as Marty McFly before being replaced by Michael J. Fox.",
        "Marty McFly viaja por accidente a 1955 en un DeLorean y debe lograr que sus padres se enamoren.",
        "Marty McFly is accidentally sent back to 1955 in a DeLorean and must make his parents fall in love.",
        "",
        poster_back_to_the_future, poster_back_to_the_future_len
    },
    // 39. Inception (2010)
    {
        "Inception", 2010, "Christopher Nolan",
        "Ciencia Ficcion / Accion", "Sci-Fi / Action",
        4.2f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"No tengas miedo de sonar un poco mas a lo grande, cariño.\"", "\"You mustn't be afraid to dream a little bigger, darling.\"",
        "La pelea del pasillo giratorio se rodo de verdad en un decorado que rotaba sobre si mismo.",
        "The rotating hallway fight was shot for real inside a giant set that spun around the actors.",
        "Un ladron que roba secretos desde los suenos recibe el encargo inverso: implantar una idea.",
        "A thief who steals secrets through dreams is offered a chance to plant an idea instead.",
        "",
        poster_inception, poster_inception_len
    },
    // 40. Amélie (2001)
    {
        "Amélie", 2001, "Jean-Pierre Jeunet",
        "Comedia Romantica", "Romantic Comedy",
        4.2f, THEME_LETTERBOXD_TOP,
        "TOP LETTERBOXD", "TOP LETTERBOXD",
        "\"Son tiempos dificiles para los sonadores.\"", "\"Times are hard for dreamers.\"",
        "El papel se escribio para Emily Watson, pero no hablaba bien frances y paso a Audrey Tautou.",
        "The role was written for Emily Watson, but her French was limited and it went to Audrey Tautou.",
        "Una camarera timida de Montmartre decide cambiar en secreto la vida de quienes la rodean.",
        "A shy waitress in Montmartre secretly sets out to change the lives of the people around her.",
        "",
        poster_amelie, poster_amelie_len
    }
};

static const size_t TOTAL_EMBEDDED_MOVIES = sizeof(EMBEDDED_MOVIES) / sizeof(EMBEDDED_MOVIES[0]);
