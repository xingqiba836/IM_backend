-- Friend / profile schema extensions for IM backend
USE im_db;

ALTER TABLE `user`
    ADD COLUMN IF NOT EXISTS `nick` VARCHAR(255) NOT NULL DEFAULT '' AFTER `pwd`,
    ADD COLUMN IF NOT EXISTS `desc` VARCHAR(1024) NOT NULL DEFAULT '' AFTER `nick`,
    ADD COLUMN IF NOT EXISTS `sex` INT NOT NULL DEFAULT 0 AFTER `desc`,
    ADD COLUMN IF NOT EXISTS `icon` VARCHAR(1024) NOT NULL DEFAULT ':/res/head_1.jpg' AFTER `sex`;

-- MySQL < 8.0.12 may not support ADD COLUMN IF NOT EXISTS; run manually if needed:
-- ALTER TABLE user ADD COLUMN nick VARCHAR(255) NOT NULL DEFAULT '';
-- ALTER TABLE user ADD COLUMN `desc` VARCHAR(1024) NOT NULL DEFAULT '';
-- ALTER TABLE user ADD COLUMN sex INT NOT NULL DEFAULT 0;
-- ALTER TABLE user ADD COLUMN icon VARCHAR(1024) NOT NULL DEFAULT ':/res/head_1.jpg';

CREATE TABLE IF NOT EXISTS `friend_apply` (
    `id` INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
    `from_uid` INT NOT NULL,
    `to_uid` INT NOT NULL,
    `status` INT NOT NULL DEFAULT 0,
    UNIQUE KEY `uk_from_to` (`from_uid`, `to_uid`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

CREATE TABLE IF NOT EXISTS `friend` (
    `id` INT NOT NULL AUTO_INCREMENT PRIMARY KEY,
    `self_id` INT NOT NULL,
    `friend_id` INT NOT NULL,
    `back` VARCHAR(255) NOT NULL DEFAULT '',
    UNIQUE KEY `uk_self_friend` (`self_id`, `friend_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

UPDATE `user` SET `nick` = `name` WHERE `nick` = '' OR `nick` IS NULL;
