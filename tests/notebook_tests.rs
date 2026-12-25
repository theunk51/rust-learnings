use notebook_cli::notebook::Topic;

#[test]
fn new_topic_starts_empty() {
    let topic = Topic::new("rust");
    assert_eq!(topic.name, "rust");
    assert!(topic.notes.is_empty());
}

#[test]
fn create_note_assigns_sequential_keys() {
    let mut topic = Topic::new("rust");
    topic.create_note(String::from("First note"));
    topic.create_note(String::from("Second note"));

    assert_eq!(topic.notes.len(), 2);
    assert_eq!(topic.notes[0].key, "1");
    assert_eq!(topic.notes[0].content, "First note");
    assert_eq!(topic.notes[1].key, "2");
    assert_eq!(topic.notes[1].content, "Second note");
}

#[test]
fn create_note_allows_empty_content() {
    let mut topic = Topic::new("misc");
    topic.create_note(String::new());

    assert_eq!(topic.notes.len(), 1);
    assert_eq!(topic.notes[0].content, "");
}
