"""Testes do livro de endereços."""

from __future__ import annotations

import json

import pytest

from safuel.addresses import AddressBook, AddressError, FieldSpec, book_with


def test_save_and_load(tmp_path):
    book = AddressBook(game="SLUS-209.46")
    book.set_address("player_vehicle", 0x00200000, "u32", "teste")
    book.set_offset("vehicle_speed", "player_vehicle", 4, "f32")
    path = book.save(tmp_path / "addresses.json")

    loaded = AddressBook.load(path)
    assert loaded.game == "SLUS-209.46"
    assert loaded.fields["player_vehicle"].address == 0x00200000
    assert loaded.fields["vehicle_speed"].base == "player_vehicle"
    assert loaded.fields["vehicle_speed"].offset == 4
    assert loaded.missing() == ["vehicle_health", "vehicle_pos"]


def test_json_shape(tmp_path):
    book = AddressBook()
    book.set_address("player_money", 0x00201000, "i32")
    path = book.save(tmp_path / "a.json")
    data = json.loads(path.read_text())
    assert data["fields"]["player_money"]["address"] == "0x00201000"
    assert data["version"] == 1


def test_invalid_field_type():
    with pytest.raises(AddressError):
        FieldSpec.from_json("x", {"address": "0x1000", "type": "banana"})


def test_missing_file_returns_empty(tmp_path):
    book = AddressBook.load(tmp_path / "nao-existe.json")
    assert not book.fields
    assert set(book.missing()) == {"player_vehicle", "vehicle_speed", "vehicle_health", "vehicle_pos"}


def test_resolve_requires_pointer():
    book = AddressBook()
    book.set_offset("vehicle_speed", "player_vehicle", 4, "f32")
    with pytest.raises(AddressError):
        book.resolve("vehicle_speed", mem=None)  # base não existe


def test_book_with_helper():
    book = book_with({"player_money": (0x200000, "i32")})
    assert book.fields["player_money"].type == "i32"
